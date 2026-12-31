#include "ui/DropHint.h"

#include "ui/Colors.h"
#include "ui/Motion.h"

#include <QPainter>

namespace stasis::ui {

namespace {

constexpr int kDropBorder = 6;
constexpr qreal kDropOpacity = 0.3;
constexpr qreal kDropTextScale = 1.6;
// 第一帧就有一点蓝色反馈，再平滑拉到完全清晰。
constexpr qreal kInitialOpacity = 0.2;
constexpr int kFadeDuration = 140;

} // namespace

DropHint::DropHint(const QString &text, QWidget *parent)
    : QWidget(parent)
    , m_text(text)
    , m_motion(this)
{
    setObjectName(QStringLiteral("dropHint"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    QFont font = this->font();
    font.setPointSizeF(font.pointSizeF() * kDropTextScale);
    font.setBold(true);
    setFont(font);
    m_motion.setObjectName(QStringLiteral("stasisMotion"));
    m_motion.setDuration(kFadeDuration);
    m_motion.setEasingCurve(easeOut());
    connect(&m_motion, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_opacity = value.toReal();
        update();
    });
    hide();
}

void DropHint::showOver()
{
    setGeometry(parentWidget()->rect());
    raise();
    m_motion.stop();
    m_opacity = kInitialOpacity;
    m_motion.setStartValue(kInitialOpacity);
    m_motion.setEndValue(1.0);
    show();
    m_motion.start();
}

void DropHint::hideHint()
{
    m_motion.stop();
    hide();
}

void DropHint::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(m_opacity);
    painter.setPen(QPen(kBlue, kDropBorder, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    painter.setBrush(withOpacity(kBlue, kDropOpacity));
    const qreal half = kDropBorder / 2.0;
    painter.drawRect(QRectF(rect()).adjusted(half, half, -half, -half));

    // 下面的画面什么颜色都可能有，文字垫上底色才看得清。
    QRect label = painter.boundingRect(rect(), Qt::AlignCenter, m_text).adjusted(-24, -14, 24, 14);
    painter.setPen(Qt::NoPen);
    painter.setBrush(kBlue);
    painter.drawRoundedRect(label, label.height() / 2.0, label.height() / 2.0);
    painter.setPen(Qt::white);
    painter.drawText(label, Qt::AlignCenter, m_text);
}

} // namespace stasis::ui
