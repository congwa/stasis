#include "support/Fixture.h"

#include <QApplication>
#include <QClipboard>
#include <QCursor>
#include <QElapsedTimer>
#include <QSignalSpy>
#include <QVariantAnimation>
#include <QWheelEvent>

// 框选之前，预览鼠标所指的窗口和界面元素。
class PreviewTest : public Fixture {
    Q_OBJECT

private slots:
    void windowUnderMouseIsPreviewed();
    void previewShowsPositionAndSize();
    void elementUnderMouseIsPreviewed();
    void previewCanBeSelected();
    void previewDoesNotBlockDragging();
    void wheelChangesPreviewLevel();
    void tabSwitchesToWholeWindows();
    void slowProgramsDoNotBlockPreview();
    void fastAnswersDoNotFloodPrograms();
    void elementsAreLookedUpAgainWhileResting();
    void previewWorksOnEveryScreen();
    void previewGlidesBetweenTargets();
    void previewIgnoresPassedTargets();
    void clickSelectsWhatIsUnderMouse();
    void previewIsUsedWithoutClick_data();
    void previewIsUsedWithoutClick();
    void previewTextCanBeCopied();
    void previewIsUsedBeforeItSettles();
    void previewIsUsedOnScreenUnderMouse();
    void previewIsUsedAtScreenEdge();
    void heldMouseDoesNotUsePreview();
    void nothingIsUsedWithoutPreview();

private:
    // 不点击，按 F 固定识别出的范围，返回贴图的位置。
    QRect pinnedPreview();
};

QRect PreviewTest::pinnedPreview()
{
    qDeleteAll(pins());
    QTest::keyClick(m_overlay, Qt::Key_F);
    return pins().size() == 1 ? pins().first()->geometry() : QRect();
}

void PreviewTest::windowUnderMouseIsPreviewed()
{
    open({plainFrame()}, kWindows);
    // 重叠的地方是上面的窗口。
    hover(m_overlay, {400, 300});
    QCOMPARE(brightArea(), kFrontWindow);
    hover(m_overlay, {150, 300});
    QCOMPARE(brightArea(), kVisibleBackWindow);
    // 没有窗口的地方是整块屏幕。
    hover(m_overlay, {20, 20});
    QCOMPARE(brightArea(), QRect({}, kScreenSize));
    QVERIFY(!m_overlay->hasSelection());
    QVERIFY(!toolbar()->isVisible());

    // 从大到小、从小到大，动画的每一步都要重绘变过的地方。
    for (const QPoint &pos : {QPoint(400, 300), QPoint(150, 300)}) {
        QVERIFY(repaintsEverythingChangedBy([&] {
            hover(m_overlay, pos);
            skipMotion(20);
        }));
        QVERIFY(repaintsEverythingChangedBy([&] { skipMotion(60); }));
        QVERIFY(repaintsEverythingChangedBy([&] { skipMotion(); }));
    }
}

void PreviewTest::previewShowsPositionAndSize()
{
    // 只有位置不同的两个窗口，标签上的字也不同。
    const auto label = [this](const QRect &window) {
        open({plainFrame()}, {{window, 0}});
        hover(m_overlay, window.center());
        skipMotion();
        return m_overlay->grab(QRect(window.topLeft() - QPoint(0, 28), QSize(200, 26))).toImage();
    };
    const QImage first = label({100, 100, 300, 200});
    QVERIFY(first != label({130, 100, 300, 200}));
    QVERIFY(first != label({100, 100, 330, 200}));
    QCOMPARE(first, label({100, 100, 300, 200}));

    // 边框是蓝色，在范围的内侧，铺满屏幕的窗口也看得到。
    hover(m_overlay, {700, 500});
    skipMotion();
    const QColor corner = shown().pixelColor(1, kScreenSize.height() * kScale - 2);
    QVERIFY(corner.blue() > 200 && corner.red() < 100);
}

void PreviewTest::elementUnderMouseIsPreviewed()
{
    // 一打开就会问鼠标下面的元素，那时已经在这里。
    QCursor::setPos(kInPost);
    open({plainFrame()}, kWindows);
    hover(m_overlay, kInPost);
    // 程序回答之前先显示整个窗口。
    QCOMPARE(brightArea(), kVisibleBackWindow);
    QCOMPARE(FakeFinder::current->processId, 22);
    QCOMPARE(FakeFinder::current->asked, kInPost);
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(brightArea(), kPostText);

    // 移到旁边的头像上。
    constexpr QRect avatar(300, 420, 40, 40);
    hover(m_overlay, avatar.center());
    FakeFinder::current->answer({avatar, kPost, kPage});
    QCOMPARE(brightArea(), avatar);
    // 认不出元素时显示整个窗口。
    hover(m_overlay, {750, 450});
    FakeFinder::current->answer({});
    QCOMPARE(brightArea(), kVisibleBackWindow);
}

void PreviewTest::previewCanBeSelected()
{
    const auto frame = gradientFrame();
    open({frame}, kWindows);
    hover(m_overlay, kInPost);
    FakeFinder::current->answer(kPostElements);
    // 点的时候手抖了几个像素，也是选中预览的范围。
    drag(m_overlay, kInPost, kInPost + QPoint(3, 2));
    QCOMPARE(m_overlay->selection(), kPostText);
    QVERIFY(toolbar()->isVisible());
    const QRect pixels(kPostText.topLeft() * kScale, kPostText.size() * kScale);
    QCOMPARE(difference(exported(), frame.image.copy(pixels)), "");

    // 选中以后和手动框选的一样，可以调整，也不再预览别的窗口。
    drag(m_overlay, kPostText.topLeft(), kPostText.topLeft() - QPoint(20, 10));
    const QRect adjusted = kPostText.adjusted(-20, -10, 0, 0);
    QCOMPARE(m_overlay->selection(), adjusted);
    hover(m_overlay, {400, 300});
    turnWheel(m_overlay, {400, 300}, 1);
    QTest::keyClick(m_overlay, Qt::Key_Tab);
    QCOMPARE(m_overlay->selection(), adjusted);

    // 放弃选区以后重新预览。
    open({plainFrame()}, kWindows);
    QTest::mouseClick(m_overlay, Qt::LeftButton, {}, {400, 300});
    QCOMPARE(m_overlay->selection(), kFrontWindow);
    QTest::mouseClick(m_overlay, Qt::RightButton, {}, {150, 150});
    QVERIFY(!m_overlay->hasSelection());
    QCOMPARE(brightArea(), kVisibleBackWindow);
    // 窗口有一部分在屏幕外面，只选中屏幕上的部分。
    QTest::mouseClick(m_overlay, Qt::LeftButton, {}, {150, 150});
    QCOMPARE(m_overlay->selection(), kVisibleBackWindow);
}

void PreviewTest::previewDoesNotBlockDragging()
{
    open({plainFrame()}, kWindows);
    hover(m_overlay, kInPost);
    FakeFinder::current->answer(kPostElements);
    // 从预览框里拖到外面，得到的是拖出来的范围。
    drag(m_overlay, kInPost, {500, 550});
    QCOMPARE(m_overlay->selection(), QRect(kInPost, QPoint(499, 549)));

    // 水平拖出去又松开，没有框住任何内容，不能选中预览的窗口。
    open({plainFrame()}, kWindows);
    hover(m_overlay, {150, 150});
    drag(m_overlay, {150, 150}, {300, 150});
    QVERIFY(!m_overlay->hasSelection());

    // 按住的时候程序才回答，松开选中的仍然是按下时看到的范围。
    open({plainFrame()}, kWindows);
    hover(m_overlay, kInPost);
    QTest::mousePress(m_overlay, Qt::LeftButton, {}, kInPost);
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(brightArea(), kVisibleBackWindow);
    QTest::mouseRelease(m_overlay, Qt::LeftButton, {}, kInPost);
    QCOMPARE(m_overlay->selection(), kVisibleBackWindow);
}

void PreviewTest::wheelChangesPreviewLevel()
{
    open({plainFrame()}, kWindows);
    hover(m_overlay, kInPost);
    // 有的元素和外面一层一样大，有的不包含里面的元素（浮在外面的菜单），有的范围是空的，都不算单独的一层。
    FakeFinder::current->answer({kPostText, kPostText, {}, kPost, QRect(130, 415, 20, 20), kPage, kBackWindow});
    // 网页内容区比窗口长，只框窗口里的部分。
    constexpr QRect visiblePage(110, 120, 600, 380);
    for (const QRect &expected : {kPost, visiblePage, kVisibleBackWindow, kVisibleBackWindow}) {
        turnWheel(m_overlay, kInPost, 1);
        QCOMPARE(brightArea(), expected);
    }
    for (const QRect &expected : {visiblePage, kPost, kPostText, kPostText}) {
        turnWheel(m_overlay, kInPost, -1);
        QCOMPARE(brightArea(), expected);
    }

    // 扩大以后鼠标在这个范围里移动，预览的范围不变，移到别的地方才重新识别。
    turnWheel(m_overlay, kInPost, 1);
    constexpr QRect avatar(300, 420, 40, 40);
    hover(m_overlay, avatar.center());
    FakeFinder::current->answer({avatar, kPost, kPage});
    QCOMPARE(brightArea(), kPost);
    turnWheel(m_overlay, avatar.center(), -1);
    QCOMPARE(brightArea(), avatar);
    turnWheel(m_overlay, avatar.center(), 1);
    constexpr QRect nextPost(120, 300, 170, 100);
    constexpr QRect nextText(130, 310, 100, 30);
    hover(m_overlay, nextText.center());
    FakeFinder::current->answer({nextText, nextPost, kPage});
    QCOMPARE(brightArea(), nextText);

    // 触摸板滑动得够远才换一层，松手以后的惯性滚动不算。
    const auto swipe = [&](int pixels, Qt::ScrollPhase phase) {
        const QPoint pos = nextText.center();
        QWheelEvent event(pos, m_overlay->mapToGlobal(pos), {0, pixels}, {0, pixels * 8}, Qt::NoButton, Qt::NoModifier,
                          phase, false);
        QApplication::sendEvent(m_overlay, &event);
    };
    swipe(10, Qt::ScrollUpdate);
    QCOMPARE(brightArea(), nextText);
    swipe(200, Qt::ScrollMomentum);
    QCOMPARE(brightArea(), nextText);
    swipe(35, Qt::ScrollUpdate);
    QCOMPARE(brightArea(), nextPost);

    QTest::mouseClick(m_overlay, Qt::LeftButton, {}, nextText.center());
    QCOMPARE(m_overlay->selection(), nextPost);
}

void PreviewTest::tabSwitchesToWholeWindows()
{
    open({plainFrame()}, kWindows);
    hover(m_overlay, kInPost);
    FakeFinder::current->answer(kPostElements);
    QTest::keyClick(m_overlay, Qt::Key_Tab);
    QCOMPARE(brightArea(), kVisibleBackWindow);
    // 只识别窗口时不去问程序。
    const int count = FakeFinder::current->count;
    hover(m_overlay, kInPost + QPoint(5, 5));
    QCOMPARE(brightArea(), kVisibleBackWindow);
    QTest::qWait(200);
    QCOMPARE(FakeFinder::current->count, count);

    QTest::keyClick(m_overlay, Qt::Key_Tab);
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(brightArea(), kPostText);

    // 切换之前问的，切换以后才回答。
    hover(m_overlay, kInPost);
    QTRY_VERIFY(FakeFinder::current->done);
    QTest::keyClick(m_overlay, Qt::Key_Tab);
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(brightArea(), kVisibleBackWindow);
}

// 有的程序界面元素极多，回答一次要很久。
void PreviewTest::slowProgramsDoNotBlockPreview()
{
    open({plainFrame()}, kWindows);
    hover(m_overlay, {150, 150});
    // 还没有回答时，鼠标怎么移动都不再问，也不影响识别别的窗口。
    for (int i = 0; i < 200; ++i)
        hover(m_overlay, {150 + i, 150});
    QCOMPARE(FakeFinder::current->count, 1);
    QCOMPARE(brightArea(), kVisibleBackWindow);
    hover(m_overlay, {400, 300});
    QCOMPARE(brightArea(), kFrontWindow);
    hover(m_overlay, kInPost);

    // 终于回答了，但是鼠标早就不在那里，直接问现在的位置。
    FakeFinder::current->answer({QRect(140, 140, 30, 30)});
    QCOMPARE(brightArea(), kVisibleBackWindow);
    QTRY_COMPARE(FakeFinder::current->count, 2);
    QCOMPARE(FakeFinder::current->asked, kInPost);
    // 鼠标还在找到的元素里，先显示它。
    hover(m_overlay, kInPost + QPoint(3, 3));
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(brightArea(), kPostText);
    QTRY_COMPARE(FakeFinder::current->count, 3);

    // 鼠标已经移到另一个窗口，前一个窗口的回答不能用。
    hover(m_overlay, {400, 300});
    FakeFinder::current->answer({QRect(100, 100, 500, 390)});
    QCOMPARE(brightArea(), kFrontWindow);
    QTRY_COMPARE(FakeFinder::current->processId, 11);

    // 选好以后才回答，不影响选区。
    drag(m_overlay, {50, 50}, {200, 200});
    FakeFinder::current->answer({kFrontWindow});
    QCOMPARE(m_overlay->selection(), QRect(50, 50, 150, 150));
    QVERIFY(!FakeFinder::current->done);
}

// 浏览器马上回答大概的元素，再让网页慢慢算准确的。回答得快不代表算得完，问得太密，网页里没算完的会越积越多。
void PreviewTest::fastAnswersDoNotFloodPrograms()
{
    open({plainFrame()}, kWindows);
    QPoint pos(110, 150);
    QElapsedTimer timer;
    for (timer.start(); !timer.hasExpired(500);) {
        pos.rx() = pos.x() < 700 ? pos.x() + 1 : 110;
        hover(m_overlay, pos);
        if (FakeFinder::current->done)
            FakeFinder::current->answer({});
        QTest::qWait(1);
    }
    QVERIFY2(FakeFinder::current->count <= 11, qPrintable(QString::number(FakeFinder::current->count)));
    // 停下来的位置一定会问到。
    QTRY_COMPARE(FakeFinder::current->asked, pos);
}

// 网页第一次只给出大概的元素，准确的结果要再问一次才有；还没打开辅助功能的程序，过一会才有元素。
void PreviewTest::elementsAreLookedUpAgainWhileResting()
{
    open({plainFrame()}, kWindows);
    hover(m_overlay, kInPost);
    FakeFinder::current->answer({kPage});
    QCOMPARE(FakeFinder::current->count, 1);
    QTRY_COMPARE(FakeFinder::current->count, 2);
    QCOMPARE(FakeFinder::current->asked, kInPost);
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(brightArea(), kPostText);

    // 鼠标一直不动时，问的次数越来越少，最后不再问。
    QElapsedTimer sinceLast;
    int count = 2;
    for (sinceLast.start(); !sinceLast.hasExpired(2500);) {
        QTest::qWait(10);
        if (!FakeFinder::current->done)
            continue;
        FakeFinder::current->answer(kPostElements);
        ++count;
        sinceLast.start();
    }
    QVERIFY(count <= 6);
}

void PreviewTest::previewWorksOnEveryScreen()
{
    // 窗口横跨两块屏幕，每块屏幕只框自己的部分。
    const int width = kScreenSize.width();
    constexpr QRect window(500, 100, 600, 300);
    open({plainFrame(), plainFrame({width, 0})}, {{window, 0}});
    CaptureOverlay *second = secondOverlay();
    hover(m_overlay, {700, 200});
    QCOMPARE(brightArea(), QRect(500, 100, 300, 300));
    // 键盘在哪块屏幕上都有效，和鼠标的位置无关。
    QTest::keyClick(second, Qt::Key_Tab);
    hover(second, {100, 200});
    QTest::mouseClick(second, Qt::LeftButton, {}, {100, 200});
    QCOMPARE(second->selection(), QRect(0, 100, 300, 300));

    // 一块屏幕上有了选区，另一块不再预览。
    hover(m_overlay, {20, 20});
    QVERIFY(brightArea().isEmpty());
}

// 换到另一个范围时平滑地移过去。大小不同的窗口之间瞬间切换，屏幕会一明一暗地闪。
void PreviewTest::previewGlidesBetweenTargets()
{
    // 刚打开时没有上一个范围，直接显示鼠标所在的窗口。
    QCursor::setPos(150, 300);
    open({plainFrame()}, kWindows);
    QCOMPARE(shownArea(), kVisibleBackWindow);

    // 换到小的窗口：从原来的范围开始，越来越小。
    hover(m_overlay, {400, 300});
    QRect last = kVisibleBackWindow;
    for (int time : {20, 50, 80}) {
        skipMotion(time);
        const QRect area = shownArea();
        QVERIFY(area != last && last.contains(area));
        QVERIFY(area != kFrontWindow && area.contains(kFrontWindow));
        last = area;
    }
    // 不用再动鼠标，很快就到。
    QTRY_COMPARE_WITH_TIMEOUT(shownArea(), kFrontWindow, 400);

    // 还没移到就换了方向，从现在的位置接着走，不跳回去。
    hover(m_overlay, {150, 300});
    skipMotion(40);
    const QRect halfway = shownArea();
    QVERIFY(halfway.contains(kFrontWindow) && halfway != kFrontWindow && halfway != kVisibleBackWindow);
    hover(m_overlay, {400, 300});
    skipMotion(0);
    const QRect turned = shownArea();
    QVERIFY(halfway.contains(turned) && turned != kFrontWindow);

    // 动画没播完就点击，选中的是要去的范围。
    QTest::mousePress(m_overlay, Qt::LeftButton, {}, {400, 300});
    QCOMPARE(shownArea(), kFrontWindow);
    QTest::mouseRelease(m_overlay, Qt::LeftButton, {}, {400, 300});
    QCOMPARE(m_overlay->selection(), kFrontWindow);
    QCursor::setPos(0, 0);
}

// 鼠标扫过一排按钮时，指到的一会是小按钮，一会是空隙后面的大容器。跟着每一个变，亮的地方就忽大忽小。
void PreviewTest::previewIgnoresPassedTargets()
{
    QCursor::setPos(400, 300);
    open({plainFrame()}, kWindows);
    QCOMPARE(shownArea(), kFrontWindow);

    QElapsedTimer timer;
    for (timer.start(); !timer.hasExpired(300);) {
        for (const QPoint &pos : {QPoint(150, 300), QPoint(400, 300)}) {
            hover(m_overlay, pos);
            QTest::qWait(5);
        }
    }
    QCOMPARE(shownArea(), kFrontWindow);
    // 经过别处又回来，停下以后也没有多余的动作。先画完鼠标移动时的变化。
    QCoreApplication::processEvents();
    m_monitor.painted = {};
    QTest::qWait(200);
    QVERIFY(m_monitor.painted.isEmpty());

    // 停在新的地方，很快就移过去。
    hover(m_overlay, {150, 300});
    QTRY_COMPARE_WITH_TIMEOUT(shownArea(), kVisibleBackWindow, 500);

    // 滚轮和 Tab 是明确的操作，不用等。
    hover(m_overlay, kInPost);
    // 先回答之前经过的位置，才会问现在的。
    FakeFinder::current->answer({});
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(FakeFinder::current->asked, kInPost);
    QCOMPARE(brightArea(), kPostText);
    const auto *motion = m_session->findChild<QVariantAnimation *>();
    turnWheel(m_overlay, kInPost, 1);
    QCOMPARE(motion->state(), QAbstractAnimation::Running);
    skipMotion();
    QTest::keyClick(m_overlay, Qt::Key_Tab);
    QCOMPARE(motion->state(), QAbstractAnimation::Running);
    QCursor::setPos(0, 0);
}

// 移过去马上点击，预览框还没跟上，选中的也是鼠标下面的，不会是上一个。
void PreviewTest::clickSelectsWhatIsUnderMouse()
{
    open({plainFrame()}, kWindows);
    hover(m_overlay, {150, 300});
    QCOMPARE(brightArea(), kVisibleBackWindow);
    hover(m_overlay, {400, 300});
    QTest::mousePress(m_overlay, Qt::LeftButton, {}, {400, 300});
    QCOMPARE(shownArea(), kFrontWindow);
    QTest::mouseRelease(m_overlay, Qt::LeftButton, {}, {400, 300});
    QCOMPARE(m_overlay->selection(), kFrontWindow);

    // 程序还没回答新位置的元素：上一个位置的正文不在鼠标下面，外面的帖子还在。
    open({plainFrame()}, kWindows);
    hover(m_overlay, kInPost);
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(brightArea(), kPostText);
    QTest::mouseClick(m_overlay, Qt::LeftButton, {}, {450, 430});
    QCOMPARE(m_overlay->selection(), kPost);
}

void PreviewTest::previewIsUsedWithoutClick_data()
{
    QTest::addColumn<QKeySequence>("shortcut");
    QTest::newRow("固定") << QKeySequence(Qt::Key_F);
    QTest::newRow("鼠标中键") << QKeySequence();
    QTest::newRow("复制") << QKeySequence(QKeySequence::Copy);
    QTest::newRow("回车") << QKeySequence(Qt::Key_Return);
    QTest::newRow("小键盘的回车") << QKeySequence(Qt::Key_Enter);
    QTest::newRow("保存") << QKeySequence(QKeySequence::Save);
}

// 不用先点一下选中，直接处理识别出的范围，结果和选中以后再处理一样。
void PreviewTest::previewIsUsedWithoutClick()
{
    QFETCH(QKeySequence, shortcut);
    const auto preview = [this] {
        open({gradientFrame()}, kWindows);
        hover(m_overlay, kInPost);
        FakeFinder::current->answer(kPostElements);
        // 用滚轮扩大以后是外面那一层。
        turnWheel(m_overlay, kInPost, 1);
    };
    preview();
    QTest::mouseClick(m_overlay, Qt::LeftButton, {}, kInPost);
    QCOMPARE(m_overlay->selection(), kPost);
    const QImage expected = exported();

    preview();
    QGuiApplication::clipboard()->clear();
    QSignalSpy finished(m_session.get(), &CaptureSession::finished);
    QImage image;
    if (shortcut == QKeySequence::Save) {
        const QTemporaryDir directory;
        const QString path = directory.filePath("截图.png");
        saveWith([&](QFileDialog *dialog) {
            dialog->selectFile(path);
            QMetaObject::invokeMethod(dialog, "accept");
        });
        image = QImage(path).convertToFormat(expected.format());
        image.setDevicePixelRatio(kScale);
    } else if (shortcut.isEmpty()) {
        QTest::mouseClick(m_overlay, Qt::MiddleButton, {}, kInPost);
    } else {
        QTest::keySequence(m_overlay, shortcut);
    }
    QCOMPARE(finished.count(), 1);
    if (!pins().isEmpty()) {
        QCOMPARE(pins().size(), 1);
        QCOMPARE(pins().first()->geometry(), kPost);
        image = copiedPin(pins().first());
    } else if (image.isNull()) {
        image = QGuiApplication::clipboard()->image();
    }
    QCOMPARE(difference(image, expected), "");

    // 和框选过的一样，下次可以恢复这个选区，也可以接着改这张截图。
    open({plainFrame()});
    QTest::keyClick(m_overlay, Qt::Key_Space);
    QCOMPARE(m_overlay->selection(), kPost);
    showEarlier();
    QCOMPARE(difference(exported(), expected), "");
}

void PreviewTest::previewTextCanBeCopied()
{
    open({textFrame({{{320, 260}, "窗口里的文字"}, {{120, 560}, "窗口外面"}})}, kWindows);
    hover(m_overlay, {400, 300});
    QGuiApplication::clipboard()->clear();
    QSignalSpy finished(m_session.get(), &CaptureSession::finished);
    QTest::keyClick(m_overlay, Qt::Key_O);
    QVERIFY(finished.wait());
    QCOMPARE(QGuiApplication::clipboard()->text(), "窗口里的文字");
}

// 移过去马上按键，预览框还没跟上，处理的也是鼠标下面的，和点击时选中的一样。
void PreviewTest::previewIsUsedBeforeItSettles()
{
    open({plainFrame()}, kWindows);
    hover(m_overlay, {150, 300});
    QCOMPARE(brightArea(), kVisibleBackWindow);
    hover(m_overlay, {400, 300});
    QCOMPARE(pinnedPreview(), kFrontWindow);

    // 程序还没回答新位置的元素。
    open({plainFrame()}, kWindows);
    hover(m_overlay, kInPost);
    FakeFinder::current->answer(kPostElements);
    QCOMPARE(brightArea(), kPostText);
    hover(m_overlay, {450, 430});
    QCOMPARE(pinnedPreview(), kPost);

    // 远程控制软件发出的点击可能没有先移动鼠标。
    qDeleteAll(pins());
    open({plainFrame()}, kWindows);
    hover(m_overlay, {150, 300});
    QTest::mouseClick(m_overlay, Qt::MiddleButton, {}, {400, 300});
    QCOMPARE(pins().size(), 1);
    QCOMPARE(pins().first()->geometry(), kFrontWindow);
}

// 按键可能由另一块屏幕的窗口接收，处理的是鼠标所在的那块屏幕上的部分。
void PreviewTest::previewIsUsedOnScreenUnderMouse()
{
    constexpr QRect window(500, 100, 600, 300);
    open({plainFrame(), plainFrame({kScreenSize.width(), 0})}, {{window, 0}});
    hover(m_overlay, {700, 200});
    hover(secondOverlay(), {100, 200});
    m_overlay->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_overlay));
    QCOMPARE(pinnedPreview(), QRect(800, 100, 300, 300));
}

// 鼠标贴着屏幕的右边和下边时，坐标带小数，取整以后不能跑到屏幕外面。
void PreviewTest::previewIsUsedAtScreenEdge()
{
    constexpr QRect window(500, 300, 300, 300);
    const QPointF corner(kScreenSize.width() - 0.004, kScreenSize.height() - 0.004);
    const auto send = [&](QEvent::Type type, Qt::MouseButton button) {
        QMouseEvent event(type, corner, corner, button, button, {});
        QCoreApplication::sendEvent(m_overlay, &event);
    };
    open({plainFrame()}, {{window, 0}});
    send(QEvent::MouseMove, Qt::NoButton);
    QCOMPARE(pinnedPreview(), window);

    qDeleteAll(pins());
    open({plainFrame()}, {{window, 0}});
    send(QEvent::MouseButtonPress, Qt::MiddleButton);
    QCOMPARE(pins().size(), 1);
    QCOMPARE(pins().first()->geometry(), window);

    // 放弃选区以后，重新识别鼠标下面的窗口。
    open({plainFrame()}, {{window, 0}});
    QTest::mouseClick(m_overlay, Qt::LeftButton, {}, {600, 400});
    QCOMPARE(m_overlay->selection(), window);
    send(QEvent::MouseButtonPress, Qt::RightButton);
    send(QEvent::MouseButtonRelease, Qt::RightButton);
    QVERIFY(!m_overlay->hasSelection());
    QCOMPARE(pinnedPreview(), window);
}

// 按着左键时还不知道是点击还是框选，松开之前不处理预览的范围。
void PreviewTest::heldMouseDoesNotUsePreview()
{
    open({gradientFrame()}, kWindows);
    pressMouse(m_overlay, {400, 300});
    QGuiApplication::clipboard()->clear();
    QSignalSpy finished(m_session.get(), &CaptureSession::finished);
    tapKey(m_overlay, Qt::Key_C, 1, Qt::ControlModifier);
    for (const Qt::Key key : {Qt::Key_Return, Qt::Key_F, Qt::Key_O})
        tapKey(m_overlay, key);
    QTest::mouseClick(m_overlay, Qt::MiddleButton, {}, {400, 300});
    QCOMPARE(finished.count(), 0);
    QVERIFY(pins().isEmpty());
    QVERIFY(!m_overlay->hasSelection());
    releaseMouse(m_overlay);
    QCOMPARE(m_overlay->selection(), kFrontWindow);

    // 已经拖出范围时，复制的是拖出来的。
    open({gradientFrame()}, kWindows);
    QTest::mousePress(m_overlay, Qt::LeftButton, {}, {400, 300});
    QTest::mouseMove(m_overlay, {500, 350});
    QTest::keyClick(m_overlay, Qt::Key_Return);
    const QRect pixels(QPoint(400, 300) * kScale, QSize(100, 50) * kScale);
    QCOMPARE(difference(QGuiApplication::clipboard()->image(), gradientFrame().image.copy(pixels)), "");
    QCursor::setPos(0, 0);
}

// 鼠标不在截图窗口上时没有预览。
void PreviewTest::nothingIsUsedWithoutPreview()
{
    QCursor::setPos(-100, -100);
    open({plainFrame()}, kWindows);
    QVERIFY(brightArea().isEmpty());
    QGuiApplication::clipboard()->clear();
    QSignalSpy finished(m_session.get(), &CaptureSession::finished);
    for (const QKeySequence &shortcut : {QKeySequence(Qt::Key_F), QKeySequence(Qt::Key_O), QKeySequence(Qt::Key_Return),
                                         QKeySequence(QKeySequence::Copy), QKeySequence(QKeySequence::Save)})
        QTest::keySequence(m_overlay, shortcut);
    QCOMPARE(finished.count(), 0);
    QVERIFY(m_overlay->isEnabled() && !m_overlay->hasSelection());
    QVERIFY(pins().isEmpty());
    QVERIFY(QGuiApplication::clipboard()->image().isNull());
    QCursor::setPos(0, 0);
}

static const bool registered = registerTest<PreviewTest>();

#include "PreviewTest.moc"
