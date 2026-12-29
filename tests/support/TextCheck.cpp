#include "support/TextCheck.h"

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QGraphicsEffect>
#include <QLabel>
#include <QLineEdit>
#include <QPaintEngine>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QTextDocumentFragment>

#include <algorithm>

namespace {

// 边缘的像素可能是平滑出来的，超出这么多才算画到了外面。
constexpr qreal kTolerance = 1;
// 按钮的文字两边至少留的空隙。
constexpr int kButtonPadding = 8;

// 画出来的一段文字，坐标从控件的左上角算起。
struct PaintedText {
    QString text;
    QRectF area;
};

// 只记下控件画了哪些文字、画在哪里，不画任何东西。
class TextRecorder : public QPaintDevice, private QPaintEngine {
public:
    explicit TextRecorder(const QWidget *widget)
        : QPaintEngine(AllFeatures)
        , m_widget(widget)
    {
    }

    QList<PaintedText> texts;

    QPaintEngine *paintEngine() const override { return const_cast<TextRecorder *>(this); }

protected:
    int metric(PaintDeviceMetric metric) const override
    {
        switch (metric) {
        case PdmWidth:
            return m_widget->width();
        case PdmHeight:
            return m_widget->height();
        case PdmDpiX:
        case PdmDpiY:
        case PdmPhysicalDpiX:
        case PdmPhysicalDpiY:
            return m_widget->logicalDpiY();
        case PdmDevicePixelRatio:
            return 1;
        case PdmDevicePixelRatioScaled:
            return int(devicePixelRatioFScale());
        default:
            return QPaintDevice::metric(metric);
        }
    }

private:
    bool begin(QPaintDevice *) override { return true; }
    bool end() override { return true; }
    void updateState(const QPaintEngineState &) override { }
    void drawPixmap(const QRectF &, const QPixmap &, const QRectF &) override { }
    void drawImage(const QRectF &, const QImage &, const QRectF &, Qt::ImageConversionFlags) override { }
    void drawPath(const QPainterPath &) override { }
    void drawPolygon(const QPointF *, int, PolygonDrawMode) override { }
    Type type() const override { return User; }

    void drawTextItem(const QPointF &pos, const QTextItem &item) override
    {
        const QString text = item.text().trimmed();
        // 透明的文字看不见。
        if (text.isEmpty() || painter()->pen().color().alpha() == 0)
            return;
        // 行尾的空格不占地方。
        const qreal width = std::min(item.width(), QFontMetricsF(item.font()).horizontalAdvance(text));
        const QRectF area(pos.x(), pos.y() - item.ascent(), width, item.ascent() + item.descent());
        texts.append({text, painter()->deviceTransform().mapRect(area)});
    }

    const QWidget *m_widget;
};

// 控件原来的文字，自己画文字的控件没有。
QString sourceText(const QWidget *widget)
{
    if (const auto *label = qobject_cast<const QLabel *>(widget)) {
        const bool isRich = label->textFormat() != Qt::PlainText && Qt::mightBeRichText(label->text());
        return isRich ? QTextDocumentFragment::fromHtml(label->text()).toPlainText() : label->text();
    }
    if (const auto *button = qobject_cast<const QAbstractButton *>(widget))
        return button->text();
    return {};
}

// 控件至少要多宽才放得下它的文字，不用检查时是 0。
int neededWidth(QWidget *widget)
{
    // 推荐的宽度里有最小宽度，按钮窄一些也没关系，只要文字两边留了空。Windows 的样式留的空比 kButtonPadding 小。
    if (const auto *button = qobject_cast<QPushButton *>(widget))
        return std::min(button->fontMetrics().horizontalAdvance(button->text()) + 2 * kButtonPadding,
                        button->sizeHint().width());
    if (qobject_cast<QCheckBox *>(widget) || qobject_cast<QRadioButton *>(widget))
        return widget->sizeHint().width();
    if (qobject_cast<QComboBox *>(widget) || qobject_cast<QAbstractSpinBox *>(widget))
        return widget->sizeHint().width();
    if (const auto *field = qobject_cast<QLineEdit *>(widget)) {
        const QMargins margins = field->textMargins() + field->contentsMargins();
        const QString text = field->text().isEmpty() ? field->placeholderText() : QString();
        return field->fontMetrics().horizontalAdvance(text) + margins.left() + margins.right();
    }
    return 0;
}

// 控件在哪个可以滚动的内容里，都不在时为空。滚出去的看不见，不会和外面的重叠。
const QWidget *scrollingContent(const QWidget *widget)
{
    for (; widget->parentWidget(); widget = widget->parentWidget()) {
        const auto *area = qobject_cast<const QAbstractScrollArea *>(widget->parentWidget()->parentWidget());
        if (area && area->viewport() == widget->parentWidget())
            return widget;
    }
    return nullptr;
}

QString quoted(const QString &text)
{
    return "“" + text.simplified() + "”";
}

} // namespace

QStringList textProblems(QWidget *window)
{
    struct ShownText {
        const QWidget *widget;
        QString text;
        QRect area;
    };
    QList<ShownText> shown;
    QStringList problems;
    QList<QWidget *> widgets = window->findChildren<QWidget *>();
    widgets.prepend(window);
    widgets.removeIf(
        [window](const QWidget *widget) { return !widget->isVisible() || widget->window() != window->window(); });

    for (QWidget *widget : std::as_const(widgets)) {
        // 半透明的效果先把文字画成图片，那样记录不到。
        if (QGraphicsEffect *effect = widget->graphicsEffect())
            effect->setEnabled(false);
        TextRecorder recorder(widget);
        widget->render(&recorder, {}, {}, QWidget::RenderFlags());
        if (QGraphicsEffect *effect = widget->graphicsEffect())
            effect->setEnabled(true);

        const QString source = sourceText(widget);
        if (const int needed = neededWidth(widget); needed > widget->width())
            problems.append(QString("%1太窄：宽 %2，需要 %3")
                                .arg(quoted(source.isEmpty() ? widget->objectName() : source))
                                .arg(widget->width())
                                .arg(needed));
        for (qsizetype i = 0; i < recorder.texts.size(); ++i) {
            const auto &[text, area] = recorder.texts[i];
            // QLabel 会裁掉画到边距里的文字。
            const QRect inside = qobject_cast<QLabel *>(widget) ? widget->contentsRect() : widget->rect();
            const QRectF room = QRectF(inside).adjusted(-kTolerance, -kTolerance, kTolerance, kTolerance);
            if (!room.contains(area))
                problems.append(QString("%1画到了外面：控件 %2×%3，文字在 (%4, %5)，大小 %6×%7")
                                    .arg(quoted(text))
                                    .arg(widget->width())
                                    .arg(widget->height())
                                    .arg(area.x())
                                    .arg(area.y())
                                    .arg(area.width())
                                    .arg(area.height()));
            if (!source.isEmpty() && text.contains(u'…') && !source.contains(u'…'))
                problems.append(quoted(source) + "被省略成" + quoted(text));
            if (i == 0)
                continue;
            const auto &[before, areaBefore] = recorder.texts[i - 1];
            if (area.top() >= areaBefore.bottom() - kTolerance && before.back().isLower() && text.front().isLower()
                && source.contains(before.section(u' ', -1) + text.section(u' ', 0, 0)))
                problems.append(quoted(source) + "里有单词断成了两行：" + quoted(before.section(u' ', -1)) + "和"
                                + quoted(text.section(u' ', 0, 0)));
        }

        // 每一层上级都要放得下它。可以滚动的只看宽度，而且外面的几层不用再看。
        for (const auto &[text, area] : std::as_const(recorder.texts)) {
            QRect inWindow = area.toAlignedRect().adjusted(1, 1, -1, -1);
            for (const QWidget *child = widget; child != window; child = child->parentWidget()) {
                const QWidget *parent = child->parentWidget();
                inWindow.translate(child->pos());
                const bool scrolls = child == scrollingContent(widget);
                const QRect inside = scrolls ? QRect(inWindow.x(), 0, inWindow.width(), 1) : inWindow;
                if (!parent->rect().contains(inside)) {
                    problems.append(
                        QString("%1超出了上级控件 %2").arg(quoted(text), parent->metaObject()->className()));
                    break;
                }
                if (scrolls)
                    break;
            }
            shown.append(
                {widget, text,
                 QRect(widget->mapTo(window, area.topLeft().toPoint()), area.size().toSize()).adjusted(1, 1, -1, -1)});
        }
    }

    for (qsizetype i = 0; i < shown.size(); ++i) {
        for (qsizetype j = i + 1; j < shown.size(); ++j) {
            if (shown[i].widget != shown[j].widget
                && scrollingContent(shown[i].widget) == scrollingContent(shown[j].widget)
                && shown[i].area.intersects(shown[j].area))
                problems.append(quoted(shown[i].text) + "和" + quoted(shown[j].text) + "重叠");
        }
        for (const QWidget *widget : std::as_const(widgets)) {
            const bool isControl = qobject_cast<const QAbstractButton *>(widget)
                || qobject_cast<const QLineEdit *>(widget) || qobject_cast<const QComboBox *>(widget);
            const QWidget *owner = shown[i].widget;
            if (isControl && scrollingContent(widget) == scrollingContent(owner) && widget != owner
                && !widget->isAncestorOf(owner) && !owner->isAncestorOf(widget)
                && QRect(widget->mapTo(window, QPoint()), widget->size()).intersects(shown[i].area))
                problems.append(quoted(shown[i].text) + "被" + quoted(sourceText(widget))
                                + widget->metaObject()->className() + "挡住");
        }
    }
    problems.removeDuplicates();
    return problems;
}
