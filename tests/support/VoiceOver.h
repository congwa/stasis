#pragma once

#include <QAbstractButton>
#include <QAccessible>
#include <QTest>

// 像旁白那样切换 button，不经过鼠标和键盘。
inline void toggleByVoiceOver(QAbstractButton *button)
{
    QVERIFY(button);
    QAccessible::queryAccessibleInterface(button)->actionInterface()->doAction(
        QAccessibleActionInterface::toggleAction());
}
