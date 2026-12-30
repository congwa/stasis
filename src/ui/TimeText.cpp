#include "ui/TimeText.h"

namespace stasis::ui {

QString timeText(qint64 time)
{
    const qint64 seconds = time / 1000;
    const QString text = QStringLiteral("%1:%2").arg(seconds / 60 % 60, 2, 10, u'0').arg(seconds % 60, 2, 10, u'0');
    return seconds < 3600 ? text : QStringLiteral("%1:%2").arg(seconds / 3600).arg(text);
}

} // namespace stasis::ui
