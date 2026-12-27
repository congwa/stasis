#pragma once

#include "ui/ScaledImage.h"

#include <QAbstractScrollArea>
#include <QHash>
#include <QList>
#include <QPoint>
#include <QTimer>

#include <optional>

class QAbstractButton;

namespace stasis::collage {

class Document;

// 拼图窗口左边的图片列表，每行是序号和预览图。点一行选中它，上下拖动换顺序，鼠标在一行上时右上角有删除它的按钮，
// 能合成一张的两行之间有“合成一张”按钮。
class ImageList : public QAbstractScrollArea {
    Q_OBJECT

public:
    ImageList(Document *document, QWidget *parent);

    // rows 里的每一张都能和它后面的一张合成一张。
    void setJoinable(const QList<int> &rows);

signals:
    // 用户要把第 row 张和它后面的一张合成一张。
    void joinClicked(int row);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void scrollContentsBy(int dx, int dy) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    // 按住的一行。
    struct Drag {
        int row;
        // 按下时鼠标的高度，和现在的，从看得见的范围的上边算起。
        int start;
        int mouse;
        // 鼠标到这一行上边的距离。
        int grab;
        // 这一行跟着鼠标到了哪里，从列表的最上面算起。
        int top;
        // 移动得够远才算拖动，点一下时手抖不会换顺序。
        bool moving = false;
    };

    // pos 是看得见的范围里的位置，没有指着图片时是 -1。
    int rowAt(const QPoint &pos) const;
    bool isDragging() const { return m_drag && m_drag->moving; }
    void paintRow(QPainter &painter, int row, int top);
    // 拼图变了。
    void refresh();
    void updateScrollBar();
    // 行里的按钮跟着行移动。
    void updateButtons();
    // 鼠标或者它下面的内容移动了。
    void followMouse();
    void scrollAtEdge();
    void stopDragging();
    void removeHovered();

    Document *m_document = nullptr;
    // 按图片的 cacheKey() 找。
    QHash<qint64, ui::ScaledImage> m_previews;
    int m_selected = -1;
    // 鼠标在看得见的范围里的位置，不在列表上时为空。
    std::optional<QPoint> m_mouse;
    std::optional<Drag> m_drag;
    QAbstractButton *m_removeButton = nullptr;
    QList<int> m_joinable;
    // 和 m_joinable 一一对应，多出来的隐藏着，下次再用。
    QList<QAbstractButton *> m_joinButtons;
    // 拖到上下边缘附近时，鼠标不动也一直滚动。
    QTimer m_scrollTimer;
};

} // namespace stasis::collage
