#include "support/SizeFixture.h"

#include <QClipboard>

namespace {

// size 的宽高比和 ratio 相差不超过一个像素。
bool matches(const QSize &size, const QSize &ratio)
{
    const qreal wanted = qreal(ratio.width()) / ratio.height();
    return std::abs(size.width() - size.height() * wanted) <= 1 && std::abs(size.height() - size.width() / wanted) <= 1;
}

const QMap<QString, QSize> kRatios{{"1:1", {1, 1}},   {"4:3", {4, 3}}, {"3:2", {3, 2}},
                                   {"16:9", {16, 9}}, {"3:4", {3, 4}}, {"9:16", {9, 16}}};

} // namespace

// 在选区的尺寸旁边选择宽高比。
class SelectionRatioTest : public SizeFixture {
    Q_OBJECT

private slots:
    void ratioChangesSelection_data();
    void ratioChangesSelection();
    void ratioLeavesNoBlankArea();
    void ratioIsKeptWhileDragging_data();
    void ratioIsKeptWhileDragging();
    void ratioIsKeptByOtherSelections();
    void ratioIsKeptByUnselectedPreview();
    void typedSizeFollowsRatio();
    void nextCaptureIsFree();
};

void SelectionRatioTest::ratioChangesSelection_data()
{
    QTest::addColumn<QRect>("selection");
    QTest::addColumn<QRect>("expected");
    // 宽不变，算出高。
    QTest::newRow("1:1") << kSelection << QRect(200, 160, 1000, 1000);
    QTest::newRow("4:3") << kSelection << QRect(200, 160, 1000, 750);
    QTest::newRow("3:2") << kSelection << QRect(200, 160, 1000, 667);
    QTest::newRow("16:9") << kSelection << QRect(200, 160, 1000, 563);
    // 往回挪也放不下，按比例缩小。
    QTest::newRow("3:4") << kSelection << QRect(200, 0, 900, 1200);
    QTest::newRow("9:16") << kSelection << QRect(200, 0, 675, 1200);
}

void SelectionRatioTest::ratioChangesSelection()
{
    QFETCH(QRect, selection);
    QFETCH(QRect, expected);
    const QString ratio = QTest::currentDataTag();
    const platform::ScreenFrame frame = gradientFrame();
    openAt(frame, selection);
    QCOMPARE(ratioButton()->text(), "自由");
    chooseRatio(ratio);
    QCOMPARE(shownSize(), text(expected.size()));
    QCOMPARE(difference(exported(), frame.image.copy(expected)), "");
    // 只差一点放不下时往上挪。
    openAt(frame, {100, 450, 200, 100});
    chooseRatio(ratio);
    const int height = qRound(400.0 * kRatios[ratio].height() / kRatios[ratio].width());
    QCOMPARE(difference(exported(), frame.image.copy(200, std::min(900, 1200 - height), 400, height)), "");
    // 换回自由，选区不变，之后可以随便拖。
    const QImage before = exported();
    chooseRatio("自由");
    QCOMPARE(difference(exported(), before), "");
    const QRect rect = m_overlay->selection();
    drag(m_overlay, endOf(rect), endOf(rect) - QPoint(20, 5));
    QCOMPARE(exported().size(), QSize(before.width() - 40, before.height() - 10));
}

void SelectionRatioTest::ratioLeavesNoBlankArea()
{
    // 右边的屏幕高出一截。按比例缩小以后只铺到左边那块，上面没有屏幕的地方不能截进去。
    const QList<platform::ScreenFrame> frames{frameAt(2), frameAt(2, {800, -100, 800, 600})};
    open(frames);
    drag(m_overlay, {100, 50}, {1100, 300});
    QVERIFY(QTest::qWaitForWindowActive(secondOverlay()));
    hover(m_overlay, {400, 200});
    QVERIFY(QTest::qWaitForWindowActive(m_overlay));
    chooseRatio("9:16");
    QCOMPARE(difference(exportedAnywhere(), frames[0].image.copy(200, 0, 675, 1200)), "");

    // 选区变矮以后只铺到右边那块，左半边已经没有屏幕。按剩下的画面算。
    open(frames);
    drag(m_overlay, {400, 200}, {1100, -100});
    QVERIFY(QTest::qWaitForWindowActive(secondOverlay()));
    hover(m_overlay, {600, 100});
    QVERIFY(QTest::qWaitForWindowActive(m_overlay));
    type(heightField(), "101");
    QCOMPARE(exportedAnywhere().size(), QSize(1400, 101));
    auto *ratio = secondOverlay()->findChild<QToolButton *>("selectionRatio");
    QVERIFY(ratio->isVisible());
    ratio->menu()->actions().at(1)->trigger();
    QCOMPARE(ratio->text(), "1:1");
    QCOMPARE(difference(exportedAnywhere(), frames[1].image.copy(0, 0, 600, 600)), "");
}

void SelectionRatioTest::ratioIsKeptWhileDragging_data()
{
    QTest::addColumn<QSize>("ratio");
    for (const auto &[name, ratio] : kRatios.asKeyValueRange())
        QTest::newRow(name.toUtf8()) << ratio;
}

void SelectionRatioTest::ratioIsKeptWhileDragging()
{
    QFETCH(QSize, ratio);
    openAt(gradientFrame(), {300, 200, 100, 50});
    chooseRatio(QTest::currentDataTag());
    using Handle = RegionSelector::Handle;
    // 每条边和每个角各往里外拖几次，最后拖到屏幕外面。
    for (const Handle handle : {Handle::TopLeft, Handle::Top, Handle::TopRight, Handle::Right, Handle::BottomRight,
                                Handle::Bottom, Handle::BottomLeft, Handle::Left}) {
        const bool left = handle == Handle::TopLeft || handle == Handle::Left || handle == Handle::BottomLeft;
        const bool right = handle == Handle::TopRight || handle == Handle::Right || handle == Handle::BottomRight;
        const bool top = handle == Handle::TopLeft || handle == Handle::Top || handle == Handle::TopRight;
        const bool bottom = handle == Handle::BottomLeft || handle == Handle::Bottom || handle == Handle::BottomRight;
        const QPoint outwards(left ? -1 : right ? 1 : 0, top ? -1 : bottom ? 1 : 0);
        for (const QPoint &step : {QPoint(31, 17), QPoint(-20, -10), QPoint(0, 0), QPoint(700, 700)}) {
            openAt(gradientFrame(), {300, 200, 100, 50});
            chooseRatio(QTest::currentDataTag());
            const QRectF before = m_overlay->exactSelection();
            const QPointF from(left        ? before.left()
                                   : right ? before.right()
                                           : before.center().x(),
                               top          ? before.top()
                                   : bottom ? before.bottom()
                                            : before.center().y());
            drag(m_overlay, from.toPoint(), from.toPoint() + QPoint(outwards.x() * step.x(), outwards.y() * step.y()));
            const QSize size = exported().size();
            QCOMPARE(shownSize(), text(size));
            QVERIFY2(matches(size, ratio), qPrintable(text(size)));
            const QRectF after = m_overlay->exactSelection();
            QVERIFY(QRectF(m_overlay->rect()).contains(after));
            // 对面的边或角不动。
            if (left)
                QCOMPARE(after.right(), before.right());
            if (right)
                QCOMPARE(after.left(), before.left());
            if (top)
                QCOMPARE(after.bottom(), before.bottom());
            if (bottom)
                QCOMPARE(after.top(), before.top());
            if (step.x() == 31)
                QVERIFY(after.width() > before.width() && after.height() > before.height());
            // 拖到屏幕外面时，至少有一边碰到屏幕边缘。
            if (step.x() == 700)
                QVERIFY(after.left() == 0 || after.right() == 800 || after.top() == 0 || after.bottom() == 600);
        }
    }

    // 拖过对面的角，翻到另一边。
    openAt(gradientFrame(), {300, 200, 100, 50});
    chooseRatio(QTest::currentDataTag());
    const QRectF before = m_overlay->exactSelection();
    drag(m_overlay, before.bottomRight().toPoint(), before.topLeft().toPoint() - QPoint(60, 60));
    QVERIFY(matches(exported().size(), ratio));
    QCOMPARE(m_overlay->exactSelection().bottomRight(), before.topLeft());
}

void SelectionRatioTest::ratioIsKeptByOtherSelections()
{
    open({plainFrame()}, kWindows);
    drag(m_overlay, {20, 20}, {90, 60});
    chooseRatio("16:9");
    for (const QPoint &end : {QPoint(650, 500), QPoint(410, 590), QPoint(110, 420), QPoint(420, 110)}) {
        drag(m_overlay, {400, 400}, end);
        const QSize size = exported().size();
        QVERIFY2(matches(size, {16, 9}), qPrintable(text(size)));
        QVERIFY(m_overlay->exactSelection().contains(QPointF(400, 400)));
        // 先收起来，下一次才是重新框选。
        QTest::mouseClick(m_overlay, Qt::RightButton, {}, {5, 5});
    }
    // 单击选中窗口，左上角和宽不变。
    hover(m_overlay, kFrontWindow.center());
    skipMotion();
    QTest::mouseClick(m_overlay, Qt::LeftButton, {}, kFrontWindow.center());
    QCOMPARE(ratioButton()->text(), "16:9");
    QCOMPARE(shownSize(), text({600, 338}));
    QCOMPARE(m_overlay->selection().topLeft(), kFrontWindow.topLeft());
    // 在右边、下边和左上方点一下。
    for (const QPoint &pos : {QPoint(650, 250), QPoint(400, 480), QPoint(200, 100)}) {
        QTest::mouseClick(m_overlay, Qt::LeftButton, {}, pos);
        QVERIFY2(matches(exported().size(), {16, 9}), qPrintable(shownSize()));
        QVERIFY(m_overlay->selection().contains(pos));
    }
}

// 不点下去，直接复制识别出的窗口，和点一下选中的范围一样。
void SelectionRatioTest::ratioIsKeptByUnselectedPreview()
{
    const platform::ScreenFrame frame = gradientFrame();
    open({frame}, kWindows);
    drag(m_overlay, {20, 20}, {90, 60});
    chooseRatio("16:9");
    QTest::mouseClick(m_overlay, Qt::RightButton, {}, {5, 5});
    hover(m_overlay, kFrontWindow.center());
    QTest::keyClick(m_overlay, Qt::Key_Return);
    const QRect expected(kFrontWindow.topLeft() * kScale, QSize(600, 338));
    QCOMPARE(difference(QGuiApplication::clipboard()->image(), frame.image.copy(expected)), "");
}

void SelectionRatioTest::typedSizeFollowsRatio()
{
    const platform::ScreenFrame frame = gradientFrame();
    openAt(frame, {50, 50, 200, 150});
    chooseRatio("16:9");
    type(widthField(), "1281");
    QCOMPARE(shownSize(), text({1281, 721}));
    QCOMPARE(difference(exported(), frame.image.copy(100, 100, 1281, 721)), "");
    type(heightField(), "433");
    QCOMPARE(shownSize(), text({770, 433}));
    QCOMPARE(difference(exported(), frame.image.copy(100, 100, 770, 433)), "");
    type(widthField(), "1");
    QCOMPARE(shownSize(), text({1, 1}));
    // 另一边也要放得下。
    type(heightField(), "901");
    QCOMPARE(hint(), "可以填 1 到 900");
    QTest::keyClick(heightField(), Qt::Key_Escape);
    type(heightField(), "900");
    QCOMPARE(shownSize(), text({1600, 900}));

    chooseRatio("9:16");
    QCOMPARE(shownSize(), text({675, 1200}));
    type(widthField(), "676");
    QCOMPARE(hint(), "可以填 1 到 675");
    QCOMPARE(exported().size(), QSize(675, 1200));
    QTest::keyClick(widthField(), Qt::Key_Escape);
    type(widthField(), "501");
    QCOMPARE(shownSize(), text({501, 891}));
    // 之后再拖动，仍然是这个比例。
    const QRectF rect = m_overlay->exactSelection();
    drag(m_overlay, rect.bottomRight().toPoint(), rect.bottomRight().toPoint() + QPoint(30, 10));
    QVERIFY(matches(exported().size(), {9, 16}));
}

void SelectionRatioTest::nextCaptureIsFree()
{
    chooseRatio("4:3");
    QTest::keyClick(m_overlay, Qt::Key_Return);
    openWithSelection();
    QCOMPARE(ratioButton()->text(), "自由");
    QCOMPARE(m_overlay->selection(), kSelection);
    drag(m_overlay, {600, 200}, {650, 200});
    QCOMPARE(shownSize(), text({1100, 600}));
}

static const bool registered = registerTest<SelectionRatioTest>();
#include "SelectionRatioTest.moc"
