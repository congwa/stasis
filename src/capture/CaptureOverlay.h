#pragma once

#include "capture/AnnotationView.h"
#include "capture/RegionSelector.h"
#include "capture/ScrollCapture.h"
#include "platform/ScreenCapture.h"

#include <QFont>
#include <QImage>
#include <QList>
#include <QRegion>
#include <QString>

#include <functional>
#include <memory>
#include <optional>

class QAction;
class QActionGroup;
class QUrl;

namespace stasis {

class QrCodes;
class ScrollPreview;
class SizeBar;
class TargetPicker;

// 盖在一块显示器上的截图窗口：显示定格的画面，处理这块屏幕上的选区，选区里可以画标注。
// 选区可以铺到几块屏幕上，每个窗口画自己的那一部分。选区和标注只在其中一个窗口里，鼠标移到另一块屏幕时交给那里的窗口。
// 画布是桌面，几个窗口共用一个坐标系。
// 长截图停下来以后，选区里显示长图的一部分，可以翻看，标注画在长图上，画布从长图的左上角开始。
class CaptureOverlay : public AnnotationView {
    Q_OBJECT

public:
    // 长截图的显示状态。
    struct LongView {
        Qt::Orientation direction;
        std::shared_ptr<const ScrollStitcher> stitcher;
        // 长图的左上角在内容里的位置，见 LongImage::origin。
        QPointF origin;
        // 选区里显示的内容从长图的哪里开始，单位是逻辑像素。
        int start;
        // 整块屏幕定格的画面。
        QImage screen;
    };

    // 截图窗口里的全部内容。
    struct Content {
        // 显示器的位置，见 platform::ScreenFrame::geometry。
        QRect geometry;
        // 长截图时是长图。
        QImage image;
        std::shared_ptr<annotation::MosaicTextures> textures;
        // 这个窗口里的选区，从显示器的左上角算起。
        QRectF selection = {};
        // 有选区铺到这块显示器，选区可能在另一个窗口里。
        bool covered = false;
        annotation::AnnotationLayer annotations = {};
        std::optional<LongView> longView = {};
        // 见 m_pointer。
        platform::ImagePatch pointer = {};

        // 整块屏幕定格的画面。
        const QImage &screen() const { return longView ? longView->screen : image; }
    };

    // buttons 是标注工具、撤销和重做以外可以放进工具栏的按钮，见 arrangeToolbar()。
    // tools 是所有截图窗口共用的标注工具状态，picker 是共用的智能窗口识别。
    CaptureOverlay(const platform::ScreenFrame &frame, const QList<QList<QAction *>> &buttons, ToolState *tools,
                   TargetPicker *picker);
    ~CaptureOverlay() override;

    // 勾选 action 时，工具栏下面显示 items，格式见 CaptureToolbar。只调用一次。
    void setDelayMenu(QAction *action, const QList<QList<QAction *>> &items);
    // ratios 是可以选的宽高比，列在选区的尺寸旁边。只调用一次。
    void setRatios(const QActionGroup *ratios);
    // overlays 是画面能和这块屏幕接在一起的全部窗口，包括它自己。选区可以从其中一块屏幕拖到另一块。
    // 全部窗口创建好以后调用一次，之后才能使用。
    void setJoined(const QList<CaptureOverlay *> &overlays);
    bool isJoinedWith(const CaptureOverlay *overlay) const { return m_joined.contains(overlay); }

    // 有标注，或者长图已经滚动过。这些可能花了很久，不能因为误按而丢掉。
    bool hasWork() const { return !m_annotations.isEmpty() || (m_long && lastViewStart() > 0); }
    bool hasSelection() const { return m_selector.hasSelection(); }
    // 选区在窗口里的位置，铺到别的屏幕时有一部分在窗口外面。
    QRectF exactSelection() const { return m_selector.rect().translated(-m_desktop.topLeft()); }
    // 同上，不到一个逻辑像素的部分算一个，用来摆放旁边的面板。
    QRect selection() const { return exactSelection().toAlignedRect(); }
    // 选区在这个窗口里的位置，选区可能在接在一起的另一个窗口里。没有铺到这块屏幕时为空。
    QRectF shownSelection() const;
    // 选区没有铺到别的屏幕。按物理像素比较，贴着屏幕边缘时不受浮点数误差的影响。
    bool isWithinScreen() const { return toPixels(rect()).contains(toPixels(exactSelection())); }
    // 正在拖出选区，或者拖动它的边或角。
    bool isResizingSelection() const { return m_selector.isResizing(); }
    // canReselect 返回能不能放弃现在的选区，重新框选。选区可能在另一块屏幕上，所以由外面判断。
    void setReselectCheck(std::function<bool()> canReselect) { m_canReselect = std::move(canReselect); }
    // 一个逻辑像素对应几个截图的像素。
    qreal imageScale() const { return m_image.devicePixelRatio(); }
    // 换一个范围，画好的标注留在原来的内容上。长截图的选区已经固定，不变。
    void setSelection(const QRectF &selection);
    // 接在一起的窗口里已经有选区时，把它换成 selection，由这个窗口处理，画好的标注一起接过来。有长图时不能调用。
    void takeSelection(const QRectF &selection);
    // 以后调整和拖出选区时保持的宽高比，为空时不限制。现在的选区不变。
    void setRatio(const QSize &ratio) { m_selector.setRatio(ratio); }
    // 现在的选区改成这个宽高比。只在有选区时调用。
    void applyRatio();
    // 选中鼠标下面识别出的范围，和点一下一样。只在这块屏幕上有预览时调用。
    void selectTarget();
    // 清除选区和上面的标注，长截图换回原来定格的画面。
    void clearSelection();

    // 换成长截图，之前画的标注留在原来的内容上。选区从此固定。
    void showLongImage(const LongImage &image);
    bool hasLongImage() const { return m_long.has_value(); }

    // 在定格的画面里显示截图那一刻的鼠标指针，或者去掉它。这块屏幕上没有指针时什么也不变。有长图时不能调用。
    void togglePointer();
    // 定格的画面，有长图时是长图。
    const QImage &image() const { return m_image; }

    // 结束编辑，取消选中标注，返回现在的内容。
    Content takeContent();
    // 换成 content，它的 geometry 和这块显示器相同。调用之前要先 takeContent()，全部窗口都换好以后要 updateTextures()。
    void showContent(const Content &content);
    // 接在一起的屏幕换了画面，马赛克跟着变。
    void updateTextures();

    // 选区内的原始像素加上标注，带有显示器的色彩空间，DPI 按屏幕缩放比例设置。长截图返回整张长图。
    // 铺到几块屏幕时按桌面上的位置拼起来，用其中最大的缩放比例，没有屏幕的地方是黑色。
    QImage selectedImage() const;

signals:
    void selectionStarted();
    void selectionChanged();
    // 双击选区。
    void confirmRequested();
    // 在选区所在的屏幕或者预览上按了鼠标中键。
    void pinRequested();
    // 在屏幕的 pos 点了鼠标右键。
    void backRequested(const QPoint &pos);
    // 要复制二维码的内容，或者打开二维码里的网址。
    void copyTextRequested(const QString &text);
    void openRequested(const QUrl &url);

protected:
    QRect frame() const override { return selection(); }
    QRectF exportedArea() const override;
    // 普通截图不动，长图随着翻看移动。
    QPointF canvasOffset() const override;
    QPoint imagePosition() const override { return m_long ? QPoint() : m_desktop.topLeft(); }
    QImage exportedImage(const annotation::AnnotationLayer &annotations) const override;
    AnnotationView *annotationHolder() override;
    void updateCanvas(const QRectF &area) override;
    bool isFrameEdge(const QPoint &pos) const override;
    QCursor frameCursor(const QPoint &pos) const override;
    void pressFrame(QMouseEvent *event) override;
    bool dragFrame(QMouseEvent *event) override;
    void releaseFrame(QMouseEvent *event) override;
    void updatePanels() override;
    QRect panelArea() const override { return geometry(); }
    QWidget *openMenu() const override;

    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    // 接在一起的窗口里有选区的那个，没有时为空。
    CaptureOverlay *holder() const;
    // 选区铺到的窗口，从左到右排列。
    QList<CaptureOverlay *> covered() const;
    // 选区铺到的窗口里缩放比例最大的。
    const CaptureOverlay *finest() const;
    // 选区铺到这块屏幕、在另一个窗口里时，把它和标注一起接过来。鼠标在哪块屏幕上，就由哪里的窗口处理。
    void takeSelection();
    // 用 resize 改变选区的大小，由这个窗口处理。只在选区铺到这块屏幕时调用。
    void resizeSelection(const std::function<void(RegionSelector &)> &resize);
    // 桌面上的 area 换算到屏幕定格的画面的像素，可以超出画面。
    QRect screenPixels(const QRectF &area) const { return toPixels(area.translated(-m_desktop.topLeft())); }
    // 接在一起的屏幕定格的画面，放在桌面上的位置。
    QList<annotation::Picture> desktopPictures() const;
    // 窗口里的 pos 在桌面上的位置。
    QPoint toDesktop(const QPointF &pos) const { return pos.toPoint() + m_desktop.topLeft(); }

    // 在这块屏幕上不能用左键改变选区。
    bool isSelectionFixed() const;
    // pos 是桌面上的位置。在 pos 按住选区或它的边、角，都不在时开始框选新的区域。
    void pressSelection(const QPoint &pos);
    // 在窗口里的 pos 松开。识别出的范围还停在那里时，选中的就是它。
    void releaseSelection(const QPointF &pos);
    // 翻到最后时，选区里显示的内容从长图的哪里开始。
    int lastViewStart() const;
    // 翻到长图的 start 处，超出范围时停在两头。
    void setViewStart(int start);
    // 滚轮或触摸板翻看长图。
    void scrollLongImage(const QWheelEvent *event);
    // 更新缩略图，放在不和 panels 重叠的地方。
    void updatePreview(const QRect &panels);
    RegionSelector::Handle selectionHandleAt(const QPoint &pos) const;

    // 全局坐标的 rect 在这块屏幕上的部分，换算到窗口里的坐标。
    QRect onScreen(const QRect &rect) const;
    // framed 是标签说明的选区或预览框，可以有一部分在窗口外面。size 是标签的大小。
    QRect sizeLabelRect(const QRect &framed, const QSize &size) const;
    // 写着 text 的标签有多大。
    QSize sizeOfLabel(const QString &text) const;
    // 导出的图片有多少像素。只在有选区时调用。
    QString sizeLabelText() const;
    // 窗口里亮着的一块，和画在它四周的边框、把手、尺寸标签占用的范围。
    struct Highlight {
        QRect frame;
        QRegion decoration;
    };
    // 亮着的一块从 shown 换成 next，重绘变了的地方。
    void changeHighlight(Highlight &shown, const Highlight &next);
    // 预览框移动或者换了范围。
    void onPreviewChanged();
    // 指针在桌面上占的范围。
    QRect pointerArea() const;
    void paintSelection(QPainter &painter, const QRect &dirty);
    void paintPreview(QPainter &painter, const QRect &dirty);
    void paintSizeLabel(QPainter &painter, const QRect &framed, const QString &text) const;
    void onSelectionUpdated();
    // 选区变了，更新它在这个窗口里显示的部分，重新摆放工具栏。
    void showSelection();
    // 显示或收起可以输入的尺寸。它显示时不画尺寸标签。
    void updateSizeBar();
    // 放在尺寸标签的位置，和工具栏、二级菜单重叠，或者会盖住很小的选区时，让到旁边。
    void placeSizeBar();

    // 这块屏幕在桌面上的位置，见 platform::placeOnDesktop()。
    QRect m_desktop;
    // 见 setJoined()，从左到右排列。
    QList<CaptureOverlay *> m_joined;
    std::function<bool()> m_canReselect;
    // 在选区外按下了左键，还不知道是点击还是拖动。
    bool m_pressedOutside = false;
    std::optional<LongView> m_long;
    // 定格的画面里指针所在的一块，和画面里现在的互换，就显示或去掉指针。没有指针时为空。
    platform::ImagePatch m_pointer;
    QImage m_dimmed;
    QFont m_labelFont;
    // 选区在桌面上的位置。
    RegionSelector m_selector;
    TargetPicker *m_picker = nullptr;
    // 长截图的缩略图，普通截图时隐藏。
    ScrollPreview *m_preview = nullptr;
    // 延时截图的按钮和它的二级菜单。
    QAction *m_delayAction = nullptr;
    CaptureToolbar *m_delayMenu = nullptr;
    // 可以输入的尺寸。选区铺到几块屏幕时只在第一块上显示。
    SizeBar *m_sizeBar = nullptr;
    // 选区里的二维码，长截图时是整张长图里的。
    QrCodes *m_codes = nullptr;
    // 选区在这个窗口里的部分，没有时为空。
    Highlight m_shownSelection;
    // 画 m_shownSelection 时，马赛克的纹理用的缩放比例。
    qreal m_textureScale = 0;
    // 智能窗口识别的预览框，没有时为空。
    Highlight m_shownPreview;
    QString m_previewLabel;
    // 在这个窗口里按下了右键，还没有松开。
    bool m_rightPressed = false;
};

} // namespace stasis
