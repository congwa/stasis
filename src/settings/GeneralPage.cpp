#include "settings/GeneralPage.h"

#include "platform/LoginItem.h"
#include "settings/PageLayout.h"
#include "ui/Alerts.h"
#include "ui/Language.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>

namespace stasis::settings {

namespace {

QString startupHint()
{
#ifdef Q_OS_MACOS
    return GeneralPage::tr("settings.general.launchAtLogin.macos");
#else
    return GeneralPage::tr("settings.general.launchAtLogin.windows");
#endif
}

// 自动启动在系统设置里关掉以后，怎样重新打开。
QString deniedHint()
{
#ifdef Q_OS_MACOS
    return GeneralPage::tr("settings.general.launchDenied.macos");
#else
    return GeneralPage::tr("settings.general.launchDenied.windows");
#endif
}

} // namespace

GeneralPage::GeneralPage()
{
    createHeader(this, tr("settings.general.title"), nullptr);
    auto *content = new ScrollingContent;
    layout()->addWidget(content);
    auto *card = new Card(content->widget());
    content->contentLayout()->addWidget(card);
    content->contentLayout()->addStretch();

    auto *row = new QWidget(card);
    auto *language = new QComboBox(row);
    language->addItem(tr("settings.general.language.system"));
    for (const ui::Language &each : ui::languages())
        language->addItem(each.name, each.tag);
    language->setCurrentIndex(std::max(language->findData(ui::savedLanguage()), 0));
    connect(language, &QComboBox::activated, this, [language] { ui::setLanguage(language->currentData().toString()); });
    QGridLayout *rowLayout = createRowLayout(row);
    rowLayout->setColumnStretch(0, 1);
    rowLayout->addWidget(new QLabel(tr("settings.general.language"), row), 0, 0);
    rowLayout->addWidget(language, 0, 1);
    card->layout()->addWidget(row);

    auto *button = new QCheckBox(tr("settings.general.launchAtLogin"));
    QLabel *hint = createDetail(startupHint(), card);
    hint->setWordWrap(true);
    addOption(card, button)->addWidget(hint);

    const auto refresh = [button] {
        // 只是显示现在的状态，不算用户切换。
        const QSignalBlocker blocker(button);
        button->setChecked(platform::loginItem() == platform::LoginItem::On);
    };
    refresh();
    // 用户可能刚在系统设置里改过。
    connect(qApp, &QGuiApplication::applicationStateChanged, button, refresh);
    // 旁白切换它时没有 clicked()。
    connect(button, &QCheckBox::toggled, this, [refresh](bool on) {
        const QString problem = platform::setLoginItem(on);
        refresh();
        if (platform::loginItem() == platform::LoginItem::Denied) {
            if (ui::confirm(tr("settings.general.launchDenied"), deniedHint(), tr("alert.openSystemSettings")))
                platform::openLoginItemSettings();
        } else if (!problem.isEmpty()) {
            ui::showWarning(tr("settings.general.launchFailed"), problem);
        }
    });
}

} // namespace stasis::settings
