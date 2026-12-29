#include "settings/SettingsWindow.h"

#include "platform/Windowing.h"
#include "settings/AboutPage.h"
#include "settings/AppearancePage.h"
#include "settings/CapturePage.h"
#include "settings/GeneralPage.h"
#include "settings/Icon.h"
#include "settings/MosaicPage.h"
#include "settings/PageLayout.h"
#include "settings/RecordingPage.h"
#include "settings/ShortcutsPage.h"
#include "settings/ToolbarPage.h"
#include "settings/UpdatePage.h"
#include "ui/Colors.h"

#include <QHBoxLayout>
#include <QListWidget>
#include <QPainter>
#include <QScreen>
#include <QShortcut>
#include <QStackedWidget>
#include <QStyledItemDelegate>

#include <algorithm>

namespace stasis::settings {

namespace {

constexpr int kMenuWidth = 160;
constexpr int kMinHeight = 320;
// 刚打开时的高度，放不下的页面可以滚动，用户也可以拉高。
constexpr int kDefaultHeight = 640;
constexpr int kMenuMargin = 10;
constexpr int kMenuItemHeight = 32;
constexpr int kMenuItemPadding = 8;
constexpr qreal kMenuItemRadius = 8;
// 窗口的标题栏，和窗口与屏幕边缘之间至少留的空隙。
constexpr int kScreenMargin = 60;

// 画左边菜单里的一项：图标、名称，选中时有圆角的底色。
class MenuItemDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const QColor color = option.palette.color(QPalette::WindowText);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        // 按住 ⌘ 点一下会取消选中，但右边的内容不变，所以看的是当前项。
        if (static_cast<const QAbstractItemView *>(option.widget)->currentIndex() == index) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(ui::withOpacity(color, 0.1));
            painter->drawRoundedRect(option.rect, kMenuItemRadius, kMenuItemRadius);
        }
        const QRect content = option.rect.adjusted(kMenuItemPadding, 0, -kMenuItemPadding, 0);
        drawIcon(painter, {content.left(), content.center().y() - kIconSize.height() / 2 + 1},
                 index.data(Qt::DecorationRole).value<QIcon>(), color);
        painter->setPen(color);
        painter->drawText(content.adjusted(kIconSize.width() + kMenuItemPadding, 0, 0, 0), Qt::AlignVCenter,
                          index.data().toString());
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override { return {0, kMenuItemHeight}; }
};

} // namespace

SettingsWindow::SettingsWindow(GlobalShortcuts *globalShortcuts, CaptureHistory &history, update::Updater *updater)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(tr("Stasis 设置"));
    // 点空白处时接收焦点，正在等用户按键的框就会取消。
    setFocusPolicy(Qt::ClickFocus);
    new QShortcut(QKeySequence::Close, this, this, &QWidget::close);

    auto *menu = new QListWidget(this);
    menu->setFixedWidth(kMenuWidth - 2 * kMenuMargin);
    menu->setFrameShape(QFrame::NoFrame);
    menu->viewport()->setAutoFillBackground(false);
    menu->setItemDelegate(new MenuItemDelegate(menu));
    auto *pages = new QStackedWidget(this);
    pages->setFixedWidth(kPageWidth);
    connect(menu, &QListWidget::currentRowChanged, pages, &QStackedWidget::setCurrentIndex);

    new QListWidgetItem(QIcon(QStringLiteral(":/icons/keyboard.svg")), tr("快捷键"), menu);
    pages->addWidget(new ShortcutsPage(globalShortcuts));
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/capture.svg")), tr("截图"), menu);
    pages->addWidget(new CapturePage(history));
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/toolbar.svg")), tr("工具栏"), menu);
    pages->addWidget(new ToolbarPage);
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/smart-mosaic.svg")), tr("智能打码"), menu);
    pages->addWidget(new MosaicPage);
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/record.svg")), tr("录屏"), menu);
    pages->addWidget(new RecordingPage);
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/appearance.svg")), tr("外观"), menu);
    pages->addWidget(new AppearancePage);
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/general.svg")), tr("通用"), menu);
    pages->addWidget(new GeneralPage);
    m_updates = new QListWidgetItem(QIcon(QStringLiteral(":/icons/update.svg")), tr("更新"), menu);
    pages->addWidget(new UpdatePage(updater));
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/about.svg")), tr("关于"), menu);
    pages->addWidget(new AboutPage);
    menu->setCurrentRow(0);
    m_menu = menu;

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(kMenuMargin, 0, 0, 0);
    layout->setSpacing(kMenuMargin);
    auto *menuLayout = new QVBoxLayout;
    menuLayout->setContentsMargins(0, kMenuMargin, 0, kMenuMargin);
    menuLayout->addWidget(menu);
    layout->addLayout(menuLayout);
    layout->addWidget(pages);
    setMinimumHeight(kMinHeight);
    resize(sizeHint().width(), std::min(kDefaultHeight, screen()->availableGeometry().height() - kScreenMargin));
}

void SettingsWindow::showUpdates()
{
    m_menu->setCurrentItem(m_updates);
}

void SettingsWindow::closeEvent(QCloseEvent *event)
{
    // 正在等用户按键的框会取消。
    setFocus();
    QWidget::closeEvent(event);
    platform::leaveFront();
}

void SettingsWindow::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const QColor color = palette().color(QPalette::WindowText);
    painter.fillRect(0, 0, kMenuWidth, height(), ui::withOpacity(color, 0.04));
    painter.fillRect(kMenuWidth - 1, 0, 1, height(), ui::withOpacity(color, 0.1));
}

} // namespace stasis::settings
