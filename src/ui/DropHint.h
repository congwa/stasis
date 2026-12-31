#pragma once

#include "ui/Motion.h"

#include <QString>
#include <QWidget>

namespace stasis::ui {

// 拖进来的文件能接收时盖在整个窗口上，淡入提示用户可以松手了。
class DropHint : public QWidget {
    Q_OBJECT

public:
    DropHint(const QString &text, QWidget *parent);

    void showOver();
    void hideHint();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_text;
    Motion m_opacity;
};

} // namespace stasis::ui
