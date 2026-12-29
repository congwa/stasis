#include "collage/ImageList.h"

#include "collage/Document.h"
#include "collage/EdgeScroll.h"
#include "ui/Colors.h"
#include "ui/Icon.h"
#include "ui/ShortcutField.h"

#include <QAbstractButton>
#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace stasis::collage {

namespace {

constexpr int kRowHeight = 96;
constexpr qreal kRowRadius = 8;
// 左边写序号的宽度。
constexpr int kNumberWidth = 26;
// 预览图和这一行的边缘之间的空隙。
constexpr int kPreviewMargin = 8;
constexpr int kRemoveSize = 18;
constexpr int kRemoveMargin = 4;
constexpr QSize kJoinSize(66, 20);
constexpr qreal kJoinScale = 0.85;
constexpr int kWheelStep = 24;

// 盖在列表上的小圆角按钮，写着文字，没有文字时画图标。
class FloatingButton : public QAbstractButton {
public:
    FloatingButton(const QString &text, QWidget *parent)
        : QAbstractButton(parent)
    {
        setText(text);
        QFont font = this->font();
        font.setPointSizeF(font.pointSizeF() * kJoinScale);
        setFont(font);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::ArrowCursor);
        hide();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor color = palette().color(QPalette::WindowText);
        painter.setPen(ui::withOpacity(color, underMouse() ? 0.6 : 0.25));
        painter.setBrush(palette().color(QPalette::Window));
        const qreal radius = (height() - 1) / 2.0;
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
        icon().paint(&painter, rect().adjusted(2, 2, -2, -2));
        painter.setPen(color);
        painter.drawText(rect(), Qt::AlignCenter, text());
    }
};

} // namespace

ImageList::ImageList(Document *document, QWidget *parent)
    : QAbstractScrollArea(parent)
    , m_document(document)
{
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    verticalScrollBar()->setSingleStep(kWheelStep);
    viewport()->setAutoFillBackground(false);
    viewport()->setMouseTracking(true);

    m_removeButton = new FloatingButton({}, viewport());
    m_removeButton->setIcon(ui::createIcon(QStringLiteral(":/icons/close.svg")));
    m_removeButton->setFixedSize(kRemoveSize, kRemoveSize);
    m_removeButton->setToolTip(tr("collage.remove") + u'\t' + ui::shortcutText(QKeySequence(Qt::Key_Backspace)));
    connect(m_removeButton, &QAbstractButton::clicked, this, &ImageList::removeHovered);

    m_scrollTimer.setInterval(kEdgeScrollInterval);
    connect(&m_scrollTimer, &QTimer::timeout, this, &ImageList::scrollAtEdge);
    connect(document, &Document::changed, this, &ImageList::refresh);
}

int ImageList::rowAt(const QPoint &pos) const
{
    const int row = (pos.y() + verticalScrollBar()->value()) / kRowHeight;
    return row < m_document->collage().items().size() ? row : -1;
}

void ImageList::refresh()
{
    // 拖动的时候撤销或者删除了图片，拖动到此为止。
    if (!m_document->isAdjusting())
        stopDragging();
    QHash<qint64, ui::ScaledImage> previews;
    for (const Item &item : m_document->collage().items()) {
        const qint64 key = item.image.cacheKey();
        previews.insert(key, m_previews.value(key, ui::ScaledImage(item.image)));
    }
    m_previews = previews;
    updateScrollBar();

    // 在画布里选中图片，或者新加了图片时，滚动到看得见它。
    const int before = std::exchange(m_selected, m_document->selected());
    if (m_selected >= 0 && m_selected != before && !isDragging()) {
        QScrollBar *bar = verticalScrollBar();
        const int top = m_selected * kRowHeight;
        bar->setValue(std::max(std::min(bar->value(), top), top + kRowHeight - viewport()->height()));
    }
    viewport()->update();
    updateButtons();
}

void ImageList::updateScrollBar()
{
    const int height = viewport()->height();
    verticalScrollBar()->setPageStep(height);
    verticalScrollBar()->setRange(0, int(m_document->collage().items().size()) * kRowHeight - height);
}

void ImageList::updateButtons()
{
    const int row = m_mouse && !isDragging() ? rowAt(*m_mouse) : -1;
    m_removeButton->move(viewport()->width() - kRemoveSize - kRemoveMargin,
                         row * kRowHeight - verticalScrollBar()->value() + kRemoveMargin);
    m_removeButton->setVisible(row >= 0);
    for (qsizetype i = 0; i < m_joinButtons.size(); ++i) {
        const bool isShown = i < m_joinable.size() && !isDragging();
        m_joinButtons[i]->setVisible(isShown);
        if (isShown) {
            m_joinButtons[i]->move((kNumberWidth + viewport()->width() - kPreviewMargin - kJoinSize.width()) / 2,
                                   (m_joinable[i] + 1) * kRowHeight - verticalScrollBar()->value()
                                       - kJoinSize.height() / 2);
        }
    }
}

void ImageList::setJoinable(const QList<int> &rows)
{
    m_joinable = rows;
    while (m_joinButtons.size() < rows.size()) {
        auto *button = new FloatingButton(tr("collage.join"), viewport());
        button->setFixedSize(kJoinSize);
        const qsizetype i = m_joinButtons.size();
        connect(button, &QAbstractButton::clicked, this, [this, i] { emit joinClicked(m_joinable[i]); });
        m_joinButtons.append(button);
    }
    updateButtons();
}

void ImageList::followMouse()
{
    updateButtons();
    if (!m_drag)
        return;
    const int last = int(m_document->collage().items().size()) - 1;
    m_drag->top = std::clamp(m_drag->mouse + verticalScrollBar()->value() - m_drag->grab, 0, last * kRowHeight);
    m_drag->moving |= std::abs(m_drag->top - m_drag->row * kRowHeight) >= QApplication::startDragDistance();
    if (!m_drag->moving)
        return;
    const int from = m_drag->row;
    const int to = qRound(double(m_drag->top) / kRowHeight);
    m_document->adjust([from, to](Collage &collage) { collage.move(from, to); });
    m_document->select(to);
}

void ImageList::scrollAtEdge()
{
    if (isDragging())
        verticalScrollBar()->setValue(verticalScrollBar()->value()
                                      + edgeScroll(m_drag->start, m_drag->mouse, viewport()->height()));
}

void ImageList::stopDragging()
{
    m_drag.reset();
    m_scrollTimer.stop();
}

void ImageList::removeHovered()
{
    const int row = rowAt(*m_mouse);
    const int selected = m_document->selected();
    m_document->change([row](Collage &collage) { collage.remove(row); });
    // 选中的仍然是原来那张。
    if (row < selected)
        m_document->select(selected - 1);
}

void ImageList::paintEvent(QPaintEvent *)
{
    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing);
    const int scrolled = verticalScrollBar()->value();
    const int last = int(m_document->collage().items().size()) - 1;
    const int lastShown = std::min(last, (scrolled + viewport()->height()) / kRowHeight);
    for (int row = scrolled / kRowHeight; row <= lastShown; ++row) {
        if (!isDragging() || row != m_selected)
            paintRow(painter, row, row * kRowHeight - scrolled);
    }
    // 拖着的一行在最上面。
    if (isDragging())
        paintRow(painter, m_selected, m_drag->top - scrolled);
}

void ImageList::paintRow(QPainter &painter, int row, int top)
{
    const QRect area(0, top, viewport()->width(), kRowHeight);
    const QColor color = palette().color(QPalette::WindowText);
    if (row == m_selected) {
        painter.setPen(Qt::NoPen);
        for (const QColor &fill : {palette().color(QPalette::Window), ui::withOpacity(color, 0.12)}) {
            painter.setBrush(fill);
            painter.drawRoundedRect(area, kRowRadius, kRowRadius);
        }
    }
    painter.setPen(color);
    painter.drawText(QRect(0, top, kNumberWidth, kRowHeight), Qt::AlignCenter, QString::number(row + 1));

    const QRect room = area.adjusted(kNumberWidth, kPreviewMargin, -kPreviewMargin, -kPreviewMargin);
    const QImage &image = m_document->collage().items()[row].image;
    const QSize size = image.size().scaled(room.size().boundedTo(image.size()), Qt::KeepAspectRatio).expandedTo({1, 1});
    QRect preview(QPoint(), size);
    preview.moveCenter(room.center());
    m_previews.find(image.cacheKey())->paint(painter, preview);
    painter.setPen(ui::withOpacity(color, 0.2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(preview).adjusted(-0.5, -0.5, 0.5, 0.5));
}

void ImageList::resizeEvent(QResizeEvent *)
{
    updateScrollBar();
    updateButtons();
}

void ImageList::scrollContentsBy(int, int)
{
    viewport()->update();
    followMouse();
}

void ImageList::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    m_mouse = event->position().toPoint();
    const int row = rowAt(*m_mouse);
    m_document->select(row);
    if (row < 0)
        return;
    const int top = row * kRowHeight;
    const int y = m_mouse->y();
    m_drag = Drag{.row = row, .start = y, .mouse = y, .grab = y + verticalScrollBar()->value() - top, .top = top};
    m_scrollTimer.start();
}

void ImageList::mouseDoubleClickEvent(QMouseEvent *event)
{
    // Qt 只把双击的第二次按下作为双击事件发送，不当成普通的按下，点两下再拖就没有反应。
    mousePressEvent(event);
}

void ImageList::mouseMoveEvent(QMouseEvent *event)
{
    m_mouse = event->position().toPoint();
    if (m_drag)
        m_drag->mouse = m_mouse->y();
    followMouse();
}

void ImageList::mouseReleaseEvent(QMouseEvent *)
{
    stopDragging();
    m_document->finishAdjusting();
    viewport()->update();
    updateButtons();
}

void ImageList::leaveEvent(QEvent *)
{
    m_mouse.reset();
    updateButtons();
}

} // namespace stasis::collage
