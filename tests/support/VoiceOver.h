#pragma once

#include <QAbstractButton>
#include <QAccessible>
#include <QTest>

#include <algorithm>

// 像旁白那样切换 button，不经过鼠标和键盘。
inline void toggleByVoiceOver(QAbstractButton *button)
{
    QVERIFY(button);
    QAccessible::queryAccessibleInterface(button)->actionInterface()->doAction(
        QAccessibleActionInterface::toggleAction());
}

// 同上，切换 window 里写着 text 的按钮。
inline void toggleByVoiceOver(const QWidget *window, const QString &text)
{
    const auto buttons = window->findChildren<QAbstractButton *>();
    const auto button = std::ranges::find_if(
        buttons, [&](const QAbstractButton *button) { return button->isVisible() && button->text() == text; });
    QVERIFY2(button != buttons.end(), qPrintable("没有显示按钮：" + text));
    toggleByVoiceOver(*button);
}
