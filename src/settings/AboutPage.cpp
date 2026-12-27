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
    createHeader(this, tr("关于"), nullptr, tr("截图工具，可以标注、录屏和拼接图片。"));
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
    rowLayout->addWidget(createDetail(tr("版本 %1").arg(QCoreApplication::applicationVersion()), row), 1, 1,
                         Qt::AlignTop);
    app->layout()->addWidget(row);
    content->contentLayout()->addWidget(app);

    const QString project = QStringLiteral("github.com/lainbo/stasis");
    const QString projectUrl = QStringLiteral("https://") + project;
    auto *links = new Card(content->widget());
    addLink(links, QStringLiteral("GitHub"), project, projectUrl);
    addLink(links, tr("许可证"), QStringLiteral("MIT"), projectUrl + QStringLiteral("/blob/main/LICENSE"));
    // README 里的“许可证”一节。
    addLink(links, tr("用到的开源软件"), tr("查看列表"), projectUrl + QStringLiteral("#%E8%AE%B8%E5%8F%AF%E8%AF%81"));
    content->contentLayout()->addWidget(links);
    content->contentLayout()->addStretch();
}

} // namespace stasis::settings
