#pragma once

#include <QWidget>

namespace stasis::settings {

// 设置里的“关于”：现在的版本，以及项目的地址和许可证。
class AboutPage : public QWidget {
    Q_OBJECT

public:
    AboutPage();
};

} // namespace stasis::settings
