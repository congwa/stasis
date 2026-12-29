#include "settings/AboutPage.h"

#include "settings/PageLayout.h"

#include <QCoreApplication>
#include <QGridLayout>
#include <QIcon>
#include <QLabel>
#include <QVBoxLayout>

namespace stasis::settings {

namespace {

constexpr QSize kAppIconSize(64, 64);

// 在 card 里加一行，左边是 name，右边是写着 text 的链接。
void addLink(Card *card, const QString &name, const QString &text, const QString &url)
{
    auto *row = new QWidget(card);
    auto *link = new QLabel(QStringLiteral(R"(<a href="%1">%2</a>)").arg(url, text), row);
    link->setTextInteractionFlags(Qt::TextBrowserInteraction);
    link->setOpenExternalLinks(true);
    QGridLayout *layout = createRowLayout(row);
    layout->setColumnStretch(0, 1);
    layout->addWidget(new QLabel(name, row), 0, 0);
    layout->addWidget(link, 0, 1);
    card->layout()->addWidget(row);
}

} // namespace

AboutPage::AboutPage()
{
    createHeader(this, tr("settings.about.title"), nullptr, tr("settings.about.hint"));
    auto *content = new ScrollingContent;
    layout()->addWidget(content);

    auto *app = new Card(content->widget());
    auto *row = new QWidget(app);
    auto *icon = new QLabel(row);
    icon->setObjectName("appIcon");
    icon->setPixmap(QIcon(QStringLiteral(":/Stasis.ico")).pixmap(kAppIconSize, devicePixelRatio()));
    QGridLayout *rowLayout = createRowLayout(row);
    rowLayout->setColumnStretch(1, 1);
    rowLayout->addWidget(icon, 0, 0, 2, 1);
    rowLayout->addWidget(createHeading(QStringLiteral("Stasis"), 1.4, row), 0, 1, Qt::AlignBottom);
    rowLayout->addWidget(createDetail(tr("settings.about.version").arg(QCoreApplication::applicationVersion()), row), 1,
                         1, Qt::AlignTop);
    app->layout()->addWidget(row);
    content->contentLayout()->addWidget(app);

    const QString project = QStringLiteral("github.com/lainbo/stasis");
    const QString projectUrl = QStringLiteral("https://") + project;
    const QString filesUrl = projectUrl + QStringLiteral("/blob/main/");
    auto *links = new Card(content->widget());
    addLink(links, QStringLiteral("GitHub"), project, projectUrl);
    addLink(links, tr("settings.about.license"), QStringLiteral("MIT"), filesUrl + QStringLiteral("LICENSE"));
    // README 里的许可证一节，每种语言的 README 不同。
    addLink(links, tr("settings.about.openSource"), tr("settings.about.openSource.view"),
            filesUrl + tr("settings.about.openSource.file"));
    content->contentLayout()->addWidget(links);
    content->contentLayout()->addStretch();
}

} // namespace stasis::settings
