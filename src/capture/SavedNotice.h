#pragma once

#include <QPoint>
#include <QSize>
#include <QString>

#include <functional>

namespace stasis {

// 录屏存好以后，在原来工具栏的位置显示“已保存”和“剪辑”的小条，不接收键盘。过一会儿自己消失，鼠标停在上面时不消失。
// time 是录了多久，单位是毫秒。placeFor 按小条的大小算出左上角在桌面上的位置。
void showSavedNotice(const QString &path, qint64 time, const std::function<QPoint(const QSize &)> &placeFor);

// 收起它，没有显示时什么也不做。
void closeSavedNotice();

} // namespace stasis
