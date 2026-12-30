#include "capture/SavedNotice.h"

#include "capture/CaptureToolbar.h"
#include "capture/FloatingWindow.h"
#include "platform/Translation.h"
#include "platform/Windowing.h"
#include "trim/TrimWindow.h"
#include "ui/Colors.h"
#include "ui/Icon.h"
#include "ui/Panel.h"
#include "ui/TimeText.h"

#include <QAction>
#include <QBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPointer>
#include <QTimer>
#include <QToolButton>

#include <chrono>

namespace stasis {

using namespace std::chrono_literals;

namespace {

constexpr auto kShownTime = 10s;

using platform::tr;

QPointer<QWidget> notice;

// 只有这一个按钮可以点，画成蓝底白字，一眼看得到。
constexpr auto kButtonStyle = "QToolButton { background: %1; color: white; font-weight: 600; }"
                              "QToolButton:hover { background: %2; }";

// 蓝底上的图标是白色的。
QIcon whiteIcon(const QString &path, qreal ratio)
{
    QPixmap icon = ui::createIcon(path).pixmap(ui::kPanelIconSize, ratio);
    QPainter painter(&icon);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(icon.rect(), Qt::white);
    return icon;
}

} // namespace

void showSavedNotice(const QString &path, qint64 time, const std::function<QPoint(const QSize &)> &placeFor)
{
    closeSavedNotice();
    notice = createPanelWindow(QStringLiteral("savedNotice"), Qt::Tool).release();
    notice->setAttribute(Qt::WA_DeleteOnClose);

    auto *trimAction = new QAction(whiteIcon(QStringLiteral(":/icons/trim.svg"), notice->devicePixelRatio()),
                                   tr("recording.trim"), notice);
    trimAction->setPriority(QAction::HighPriority);
    trimAction->setToolTip(tr("recording.trim.hint"));
    QObject::connect(trimAction, &QAction::triggered, notice, [path] {
        closeSavedNotice();
        trim::showTrim(path);
    });
    auto *bar = new CaptureToolbar({{}, {trimAction}}, notice);
    bar->findChild<QToolButton *>()->setStyleSheet(
        QString::fromUtf8(kButtonStyle).arg(ui::kBlue.name(), ui::kBlue.darker(112).name()));
    auto *icon = new QLabel(bar);
    icon->setPixmap(
        ui::createIcon(QStringLiteral(":/icons/check.svg")).pixmap(ui::kPanelIconSize, notice->devicePixelRatio()));
    icon->setContentsMargins(6, 0, 0, 0);
    auto *text = new QLabel(tr("recording.saved").arg(ui::timeText(time)), bar);
    text->setObjectName(QStringLiteral("saved"));
    text->setContentsMargins(4, 0, 6, 0);
    auto *layout = static_cast<QBoxLayout *>(bar->layout());
    layout->insertWidget(0, icon);
    layout->insertWidget(1, text);
    bar->adjustSize();

    notice->setGeometry(QRect(placeFor(bar->size()), bar->size()));
    platform::prepareRecordingControl(notice);
    notice->setAttribute(Qt::WA_ShowWithoutActivating);
    notice->show();

    auto *timer = new QTimer(notice);
    QObject::connect(timer, &QTimer::timeout, notice, [] {
        if (!notice->underMouse())
            closeSavedNotice();
    });
    timer->start(kShownTime);
}

void closeSavedNotice()
{
    if (notice)
        notice->close();
}

} // namespace stasis
