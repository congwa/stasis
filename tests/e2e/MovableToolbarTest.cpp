#include "support/Fixture.h"

#include <QSettings>

namespace {

// 上下都放不下工具栏的选区，工具栏只能放在里面。
constexpr QRect kTall(40, 20, 720, 560);
constexpr QRect kScreen(QPoint(), kScreenSize);

} // namespace

// 工具栏挡住要标注的地方时，可以把它拖开。
class MovableToolbarTest : public Fixture {
    Q_OBJECT

private slots:
    void handleMovesToolbar();
    void gapsMoveToolbar();
    void toolbarStaysOnScreen();
    void toolbarStaysWhileAdjusting();
    void toolbarReturnsForNewSelection();
    void toolbarReturnsForOtherCaptures();
    void eachScreenHasItsOwnPlace();
    void longCapturePreviewMakesRoom();
    void toolbarMovesWhileAnnotatingPin();
    void otherToolbarsStayInPlace();

private:
    static QWidget *handleOf(const QWidget *bar) { return bar->findChild<QWidget *>("dragHandle"); }
    QWidget *handle() const { return handleOf(toolbar()); }
    static QWidget *separatorOf(const QWidget *bar)
    {
        const auto widgets = bar->findChildren<QWidget *>();
        return *std::ranges::find_if(
            widgets, [](const QWidget *widget) { return widget->property("stasisSeparator").toBool(); });
    }
    void select(const QRect &selection)
    {
        drag(m_overlay, selection.topLeft(), selection.topLeft() + QPoint(selection.width(), selection.height()));
    }
    // 重新截图，框选 selection。
    void openSelected(const QRect &selection)
    {
        open({plainFrame()});
        select(selection);
    }
    // 框选 selection 以后，没有拖动过的工具栏在哪里。
    QRect automaticPlace(const QRect &selection)
    {
        openSelected(selection);
        return toolbar()->geometry();
    }
};

// 工具栏挡住的地方画不了标注，拖开以后就能画。
void MovableToolbarTest::handleMovesToolbar()
{
    openSelected(kTall);
    const ToolSpec &spec = toolSpec(Tool::Rectangle);
    QVERIFY(openTool(spec));
    const QImage blank = exported();
    const QRect bar = toolbar()->geometry();
    const QRect menu = propertyBar()->geometry();
    QVERIFY(kTall.contains(bar.center()));
    draw(spec, bar.topLeft() + QPoint(2, 2), bar.center());
    QCOMPARE(difference(exported(), blank), "");

    QVERIFY(handle());
    QCOMPARE(handle()->cursor().shape(), Qt::SizeAllCursor);
    QVERIFY(handle()->x() < buttonIn(toolbar(), "箭头")->x());
    dragBy(handle(), {30, 5}, Qt::RightButton);
    QCOMPARE(toolbar()->geometry(), bar);
    // 二级菜单一起移动，选区不动，也不会画出标注。
    cursorRefreshes = 0;
    QVERIFY2(repaintsEverythingChangedBy([this] { dragBy(handle(), {-60, -250}); }), "有残影");
    QVERIFY(cursorRefreshes > 0);
    QCOMPARE(toolbar()->geometry(), bar.translated(-60, -250));
    QCOMPARE(propertyBar()->geometry(), menu.translated(-60, -250));
    QCOMPARE(m_overlay->selection(), kTall);
    QCOMPARE(difference(exported(), blank), "");
    // 松开以后不再跟着鼠标。
    hover(handle(), {100, 100});
    QCOMPARE(toolbar()->geometry(), bar.translated(-60, -250));

    draw(spec, bar.topLeft() + QPoint(2, 2), bar.center());
    QVERIFY(difference(exported(), blank) != "");
}

// 按钮之间的空白和分隔线也能拖动，按钮不能，包括现在不能用的。
void MovableToolbarTest::gapsMoveToolbar()
{
    openSelected(kTall);
    QRect bar = toolbar()->geometry();
    const auto expectMoved = [&](const QPoint &offset) {
        bar.translate(offset);
        QCOMPARE(toolbar()->geometry(), bar);
    };
    dragBy(separatorOf(toolbar()), {-30, -100});
    expectMoved({-30, -100});
    const QPoint margin(1, toolbar()->height() / 2);
    QVERIFY(!qobject_cast<QToolButton *>(toolbar()->childAt(margin)));
    QTest::mousePress(toolbar(), Qt::LeftButton, {}, margin);
    QTest::mouseMove(toolbar(), margin + QPoint(20, -40));
    QTest::mouseRelease(toolbar(), Qt::LeftButton, {}, margin);
    expectMoved({20, -40});

    QVERIFY(!canUndo());
    for (const char *name : {"撤销", "箭头", "复制"}) {
        dragBy(buttonIn(toolbar(), name), {-40, -90});
        expectMoved({});
    }
    QCOMPARE(m_overlay->selection(), kTall);
}

void MovableToolbarTest::toolbarStaysOnScreen()
{
    openSelected(kTall);
    QVERIFY(openTool(toolSpec(Tool::Rectangle)));
    const auto expectVisible = [this] {
        QVERIFY(kScreen.contains(toolbar()->geometry()));
        QVERIFY(kScreen.contains(propertyBar()->geometry()));
        QVERIFY(!toolbar()->geometry().intersects(propertyBar()->geometry()));
    };
    dragBy(handle(), {-2000, -2000});
    expectVisible();
    QCOMPARE(toolbar()->geometry().topLeft(), kScreen.topLeft());
    dragBy(handle(), {2000, 2000});
    expectVisible();
    const QRect corner = toolbar()->geometry();
    QCOMPARE(corner.bottomRight(), kScreen.bottomRight());
    // 下面放不下二级菜单时放在上面，打开和收起工具时，工具栏都不动。
    QVERIFY(propertyBar()->geometry().bottom() < corner.top());
    closeTool();
    QCOMPARE(toolbar()->geometry(), corner);
    QVERIFY(openTool(toolSpec(Tool::Text)));
    QCOMPARE(toolbar()->geometry(), corner);
    expectVisible();

    // 工具栏里按钮很少时，二级菜单比它宽。
    QSettings().setValue("toolbar/buttons", QStringList{"copy", "leave"});
    openSelected(kTall);
    QTest::keyClick(m_overlay, Qt::Key_3);
    QVERIFY(propertyBar()->width() > toolbar()->width());
    dragBy(handle(), {-2000, -200});
    expectVisible();
    QCOMPARE(toolbar()->x(), 0);
}

// 换工具、调整选区以后，工具栏留在拖到的地方。
void MovableToolbarTest::toolbarStaysWhileAdjusting()
{
    openSelected(kTall);
    dragBy(handle(), {-60, -300});
    const QRect moved = toolbar()->geometry();
    for (const ToolSpec &spec : toolSpecs()) {
        QVERIFY(openTool(spec));
        QCOMPARE(toolbar()->geometry(), moved);
        // 和工具栏右对齐，太宽时从屏幕左边开始。
        QVERIFY(propertyBar()->geometry().right() == moved.right() || propertyBar()->x() == 0);
        QVERIFY(propertyBar()->y() > moved.bottom());
    }
    closeTool();
    QTest::keyClick(m_overlay, Qt::Key_T);
    const auto *delayMenu = m_overlay->findChild<CaptureToolbar *>("delayMenu");
    QVERIFY(delayMenu->isVisible());
    QCOMPARE(delayMenu->geometry().right(), moved.right());
    QCOMPARE(toolbar()->geometry(), moved);
    QTest::keyClick(m_overlay, Qt::Key_T);

    const QPoint edge(kTall.x() + kTall.width(), 500);
    drag(m_overlay, edge, edge - QPoint(300, 0));
    QCOMPARE(m_overlay->selection(), kTall.adjusted(0, 0, -300, 0));
    QCOMPARE(toolbar()->geometry(), moved);
}

// 重新框选以后，工具栏回到新的选区旁边。
void MovableToolbarTest::toolbarReturnsForNewSelection()
{
    constexpr QRect other(620, 420, 150, 100);
    const QRect besideOther = automaticPlace(other);
    const QRect beside = automaticPlace(kSelection);
    dragBy(handle(), {50, 100});
    QVERIFY(toolbar()->geometry() != beside);
    // 在选区外面拖出新的选区。
    select(other);
    QCOMPARE(m_overlay->selection(), other);
    QCOMPARE(toolbar()->geometry(), besideOther);

    // 点右键清除选区，再框选。
    dragBy(handle(), {-50, -100});
    QTest::mouseClick(m_overlay, Qt::RightButton, {}, {10, 10});
    QVERIFY(!m_overlay->hasSelection());
    select(kSelection);
    QCOMPARE(toolbar()->geometry(), beside);
}

// 下次截图，或者翻看以前的截图时，工具栏也回到选区旁边。
void MovableToolbarTest::toolbarReturnsForOtherCaptures()
{
    const QRect besideTall = automaticPlace(kTall);
    const QRect beside = automaticPlace(kSelection);
    dragBy(handle(), {50, 100});
    clickButton(toolbar(), "复制");

    openSelected(kTall);
    QCOMPARE(toolbar()->geometry(), besideTall);
    dragBy(handle(), {-50, -300});
    showEarlier();
    QCOMPARE(m_overlay->selection(), kSelection);
    QCOMPARE(toolbar()->geometry(), beside);
    dragBy(handle(), {50, 100});
    showLater();
    QCOMPARE(m_overlay->selection(), kTall);
    QCOMPARE(toolbar()->geometry(), besideTall);
}

// 选区铺到两块屏幕时，工具栏跟着鼠标换屏幕，回来以后还在拖到的地方。
void MovableToolbarTest::eachScreenHasItsOwnPlace()
{
    const QPoint second(kScreenSize.width(), 0);
    const auto selectAcross = [this] {
        drag(m_overlay, {600, 100}, {1100, 400});
        hover(m_overlay, {700, 200});
        QVERIFY(toolbar()->isVisible());
    };
    open({plainFrame(), plainFrame(second)});
    selectAcross();
    const QRect beside = toolbar()->geometry();
    const auto *other = secondOverlay()->findChild<CaptureToolbar *>();
    hover(secondOverlay(), {100, 200});
    QVERIFY(other->isVisible());
    const QRect besideOnSecond = other->geometry();

    // 最多拖到这块屏幕的边缘。
    hover(m_overlay, {700, 200});
    dragBy(handle(), {900, -50});
    const QRect moved = toolbar()->geometry();
    QCOMPARE(moved.right(), kScreen.right());
    QCOMPARE(moved.y(), beside.y() - 50);
    hover(secondOverlay(), {100, 200});
    QVERIFY(!toolbar()->isVisible());
    QCOMPARE(other->geometry(), besideOnSecond);
    hover(m_overlay, {700, 200});
    QCOMPARE(toolbar()->geometry(), moved);

    // 在另一块屏幕上清除选区，这里也回到选区旁边。
    hover(secondOverlay(), {100, 200});
    QTest::mouseClick(secondOverlay(), Qt::RightButton, {}, {400, 500});
    selectAcross();
    QCOMPARE(toolbar()->geometry(), beside);
}

// 长图占满屏幕时，缩略图在选区里面，工具栏拖到哪里都不会盖住它。
void MovableToolbarTest::longCapturePreviewMakesRoom()
{
    ScrollingPage page({5000, 5000});
    startLongCapture(page, QRect(1, 0, 799, 600));
    page.scrollTo({0, 3000}, 200);
    clickButton(scrollToolbar(), "箭头");
    const auto *preview = m_overlay->findChild<QWidget *>("scrollPreview");
    for (const int distance : {-2000, 100, 100, 100, 2000}) {
        dragBy(handle(), {0, distance});
        QVERIFY(preview->isVisible());
        QVERIFY(preview->height() > 100);
        QVERIFY(kScreen.contains(preview->geometry()));
        QVERIFY(!preview->geometry().intersects(toolbar()->geometry() | propertyBar()->geometry()));
    }
}

void MovableToolbarTest::toolbarMovesWhileAnnotatingPin()
{
    PinnedImage *pin = pinSelection(plainFrame());
    annotatePin(pin);
    QVERIFY(openTool(toolSpec(Tool::Rectangle)));
    const QImage blank = copiedPin(pin);
    const QRect bar = onScreen(toolbar());
    const QRect menu = onScreen(propertyBar());
    QVERIFY(handle());
    dragBy(handle(), {-10, 90});
    QCOMPARE(onScreen(toolbar()), bar.translated(-10, 90));
    QCOMPARE(onScreen(propertyBar()), menu.translated(-10, 90));
    // 工具栏能点，它和图片之间的地方交给下面的程序。
    QVERIFY(pin->mask().contains(toolbar()->geometry()));
    QVERIFY(pin->mask().contains(propertyBar()->geometry()));
    QVERIFY(!pin->mask().contains(pin->mapFromGlobal(bar.center())));
    QCOMPARE(difference(copiedPin(pin), blank), "");

    // 拖动时窗口不能跟着变：每变一次，图片都会闪一下。
    const QRect window = pin->geometry();
    const QPoint grab = onScreen(handle()).center();
    const auto dragTo = [&](const QPoint &pos) { QTest::mouseMove(handle(), handle()->mapFromGlobal(pos)); };
    QTest::mousePress(handle(), Qt::LeftButton);
    dragTo(grab - QPoint(5, 5));
    const QRect whileDragging = pin->geometry();
    for (const QPoint &offset : {QPoint(-60, -300), QPoint(40, -100), QPoint(-20, 60)}) {
        dragTo(grab + offset);
        QCOMPARE(onScreen(handle()).center(), grab + offset);
        QCOMPARE(pin->geometry(), whileDragging);
    }
    dragTo(grab);
    QTest::mouseRelease(handle(), Qt::LeftButton);
    QCOMPARE(pin->geometry(), window);

    // 移动图片时工具栏跟着它，改变大小时不动。
    closeTool();
    dragPin(pin, pin->mapFromGlobal(kSelection.center()), {30, -40});
    QCOMPARE(onScreen(toolbar()), bar.translated(20, 50));
    const QRect place = kSelection.translated(30, -40);
    const QPoint corner = place.topLeft() + QPoint(2, 2);
    dragPin(pin, pin->mapFromGlobal(corner), {50, 30});
    QCOMPARE(onScreen(toolbar()), bar.translated(20, 50));
    dragPin(pin, pin->mapFromGlobal(corner + QPoint(50, 30)), {-50, -30});
    dragBy(handle(), {2000, 2000});
    QCOMPARE(onScreen(toolbar()).bottomRight(), pin->screen()->availableGeometry().bottomRight());

    // 下次标注时回到图片旁边。
    clickButton(toolbar(), "完成标注");
    QCOMPARE(pin->geometry(), place);
    annotatePin(pin);
    QCOMPARE(onScreen(toolbar()), bar.translated(30, -40));
}

// 滚动截取、延时截图和录屏的工具栏没有把手，空白处也不能拖。
void MovableToolbarTest::otherToolbarsStayInPlace()
{
    openWithSelection();
    QTest::keyClick(m_overlay, Qt::Key_T);
    const auto expectFixed = [](const QWidget *bar) {
        QVERIFY(!handleOf(bar));
        const QRect place = onScreen(bar);
        dragBy(separatorOf(bar), {-20, -30});
        QCOMPARE(onScreen(bar), place);
    };
    expectFixed(m_overlay->findChild<CaptureToolbar *>("delayMenu"));
    openRecorder();
    expectFixed(recordingBar());
    startLongCapture(ScrollingPage({5000, 5000}));
    expectFixed(scrollToolbar());
}

static const bool registered = registerTest<MovableToolbarTest>();

#include "MovableToolbarTest.moc"
