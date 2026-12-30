#pragma once

#include <QString>

namespace stasis::ui {

// 一段时间有多长，比如 00:05 或 1:02:05。time 的单位是毫秒。
QString timeText(qint64 time);

} // namespace stasis::ui
