#include "settings/AppearancePage.h"

#include "settings/PageLayout.h"
#include "ui/Appearance.h"

#include <QButtonGroup>
#include <QGridLayout>
#include <QRadioButton>

#include <utility>

namespace stasis::settings {

AppearancePage::AppearancePage()
{
    createHeader(this, tr("settings.appearance.title"), nullptr, tr("settings.appearance.hint"));
    auto *content = new ScrollingContent;
    layout()->addWidget(content);
    auto *card = new Card(content->widget());
    content->contentLayout()->addWidget(card);
    content->contentLayout()->addStretch();

    auto *schemes = new QButtonGroup(this);
    for (const auto &[scheme, name] : {
             std::pair(Qt::ColorScheme::Unknown, tr("settings.appearance.system")),
             std::pair(Qt::ColorScheme::Light, tr("settings.appearance.light")),
             std::pair(Qt::ColorScheme::Dark, tr("settings.appearance.dark")),
         }) {
        auto *row = new QWidget(card);
        auto *button = new QRadioButton(name, row);
        button->setChecked(scheme == ui::savedColorScheme());
        // macOS 的样式会让布局把按钮四周的空白算在外面，和别的页面相比行太矮。
        button->setAttribute(Qt::WA_LayoutUsesWidgetRect);
        schemes->addButton(button, int(scheme));
        createRowLayout(row)->addWidget(button);
        card->layout()->addWidget(row);
    }
    // 旁白切换单选按钮时没有 idClicked()。
    connect(schemes, &QButtonGroup::idToggled, this, [](int id, bool on) {
        if (on)
            ui::setColorScheme(Qt::ColorScheme(id));
    });
}

} // namespace stasis::settings
