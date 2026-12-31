#pragma once

#include "capture/CaptureHistory.h"
#include "platform/ScreenCapture.h"

#include <QList>
#include <QObject>
#include <QTimer>

#include <memory>
#include <vector>

class QAction;
class QActionGroup;

namespace stasis {

class Countdown;
class Magnifier;
class ScreenRecorder;
class ScreenshotArchive;
class ScrollCapture;
class TargetPicker;
class ToolState;
enum class RecordingState;

// 一次截图：每块显示器一个覆盖窗口，同一时间只有一个选区。
// 选区确定后可以画标注，然后复制、保存或固定在屏幕上，结束截图。没有选区时，处理的是智能窗口识别找出的范围。
// 长截图在滚动截取和画标注之间来回切换。
// 录屏有自己的界面，录完就结束。
class CaptureSession : public QObject {
    Q_OBJECT

public:
    // windows 见 platform::ScreenCaptureResult。截图完成后记进 history，
    // 成品图存进 archive，它们要比这个对象活得久。
    CaptureSession(const QList<platform::ScreenFrame> &frames, const QList<platform::ScreenWindow> &windows,
                   CaptureHistory &history, ScreenshotArchive &archive, QObject *parent = nullptr);
    ~CaptureSession() override;

    void start();
    // 同上，已经选中鼠标所在的整块屏幕。
    void startFullScreen();
    // 同上，已经选中 delayEnded() 给出的区域。那块屏幕已经断开时没有选区。
    void startWith(const QRect &screen, const QRectF &selection);
    // 正在录屏时停下来保存，存好以后发出 finished()。返回有没有在录，包括已经停下、还没有存好的。
    bool keepRecording();

signals:
    // 截图结束，前台已经交还，可以开始下一次截图。截图界面可能还在淡出。
    void finished();
    // 在 finished() 之后，截图界面已经从屏幕上消失，可以销毁这个对象。
    void closed();
    // 倒数完了，要重新截屏，再用 startWith() 开始新的截图。之后没有别的信号，可以销毁这个对象。
    // screen 是显示器在全局坐标系里的位置，selection 从显示器的左上角算起。
    void delayEnded(const QRect &screen, const QRectF &selection);
    // 开始录屏、暂停、继续，或者不再录了。
    void recordingChanged(RecordingState state);

private:
    CaptureOverlay *selectedOverlay() const;
    // 盖在屏幕的 pos 处的截图窗口，没有时为空。
    CaptureOverlay *overlayAt(const QPoint &pos) const;
    // 选中 overlay 上的 selection，上面还没有标注。
    void select(CaptureOverlay *overlay, const QRectF &selection);
    // 列出可以选的宽高比。
    void createRatios();
    // 之后调整和拖出选区时保持 ratio，为空时不限制。现在的选区不变。
    void useRatio(const QSize &ratio);
    // 现在的宽高比，为空时不限制。
    QSize ratio() const;
    // 延时截图的二级菜单，格式见 CaptureToolbar。
    QList<QList<QAction *>> createDelayMenu();
    // 收起截图界面，倒数完了重新截下选区。
    void startCountdown();
    // 还没有选区时，选中鼠标下面识别出的范围。返回现在有没有选区。
    bool selectTarget();
    void updateActions();
    // 后退一步：有选区时放弃它，回到识别窗口的阶段，否则退出截图。pos 是鼠标在屏幕上的位置。
    // 选区里有标注或长图时不放弃，正在滚动的只停下来。
    void goBack(const QPoint &pos);
    // 收起工具栏下面的二级菜单，不管是标注工具的还是延时截图的。
    void closeMenu();
    void closeTool();
    // 显示的是现在的画面，不是截过的图。
    bool isCurrent() const { return m_shown == m_moments.size() - 1; }
    // 把截图界面现在的样子存进 m_moments，并返回它。
    const CaptureMoment &keepMoment();
    // 截图界面换成 m_moments 里的第 index 个，超出范围时什么也不做。
    void showMoment(qsizetype index);
    // 选区换成上次截图的，标注留在原来的内容上。标注带不过去时什么也不做。有长图时不能调用。
    void restoreSelection();
    // 显示或去掉截图那一刻的鼠标指针。不算标注的一步，不能撤销。
    void togglePointer();
    // 开始或停止长截图的滚动截取。停止后在截图窗口里显示拼好的长图。
    void setScrolling(bool scrolling);
    // 收起截图窗口，准备录屏，或者还没有录就回到截图。
    void setRecording(bool recording);
    // 把拼好的长图交给截图窗口。
    void takeLongImage();
    void copySelection();
    // 识别选区里的文字，写入剪贴板。截图界面马上淡出，识别完才结束这次截图。
    void copyText();
    void saveSelection();
    void pinSelection();
    void showOverlays();
    // 截图界面不再接收鼠标和按键，很快地淡出。已经在淡出或者看不到时什么也不做。
    void fadeOut();
    void finish();
    void end(bool restorePrevious);

    ToolState *m_tools = nullptr;
    TargetPicker *m_picker = nullptr;
    QAction *m_copyAction = nullptr;
    QAction *m_pinAction = nullptr;
    // 标注工具以外处理截图的动作，和 outputCommands() 里的功能一样。
    QList<QAction *> m_outputActions;
    QAction *m_restoreAction = nullptr;
    QAction *m_windowsOnlyAction = nullptr;
    QAction *m_pointerAction = nullptr;
    // 勾选表示正在滚动截取。
    QAction *m_scrollAction = nullptr;
    // 滚动截取时工具栏里的按钮，比截图窗口多了滚动方向。
    QList<QList<QAction *>> m_scrollToolbarItems;
    QAction *m_horizontalAction = nullptr;
    // 勾选表示在录屏的界面里。
    QAction *m_recordAction = nullptr;
    QAction *m_delayAction = nullptr;
    // 延时截图等几秒。
    QActionGroup *m_delays = nullptr;
    // 选区的宽高比，只用于这一次截图。
    QActionGroup *m_ratios = nullptr;
    QAction *m_leaveAction = nullptr;
    // 开始过长截图以后才有。
    std::unique_ptr<ScrollCapture> m_scroll;
    // 在录屏的界面里才有。
    std::unique_ptr<ScreenRecorder> m_recorder;
    // 开始延时截图以后才有。
    std::unique_ptr<Countdown> m_countdown;
    CaptureHistory &m_history;
    ScreenshotArchive &m_archive;
    // 可以来回切换的截图，从旧到新，最后一个是现在的画面。正在显示的那个，离开时才更新。
    QList<CaptureMoment> m_moments;
    qsizetype m_shown = 0;
    // 上次截图的选区，没有时为空，以及它在 m_overlays 里的哪一个上。
    QRectF m_lastSelection;
    qsizetype m_lastScreen = 0;
    std::vector<std::unique_ptr<CaptureOverlay>> m_overlays;
    // 用户关掉放大镜时为空。它是截图窗口的子控件，要先于截图窗口销毁。
    std::unique_ptr<Magnifier> m_magnifier;
    // 截图界面正在淡出时，每次变淡一点。
    QTimer m_fade;
    // 已经发出 finished()。
    bool m_isFinished = false;
};

} // namespace stasis
