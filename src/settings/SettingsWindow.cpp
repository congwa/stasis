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
#include "ui/Motion.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPainter>
#include <QScreen>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QVariantAnimation>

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
constexpr int kSlideDuration = 240;
// 窗口的标题栏，和窗口与屏幕边缘之间至少留的空隙。
constexpr int kScreenMargin = 60;

// 画左边菜单里的一项：图标和名称。选中的底色条由 SidebarMenu 平滑滑动绘制。
class MenuItemDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const QColor color = option.palette.color(QPalette::WindowText);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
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

// 左侧导航菜单：选中项的圆角底色在切换时平滑滑动，不再瞬间跳变。
class SidebarMenu : public QListWidget {
public:
    explicit SidebarMenu(QWidget *parent)
        : QListWidget(parent)
        , m_slide(this)
    {
        setFixedWidth(kMenuWidth - 2 * kMenuMargin);
        setFrameShape(QFrame::NoFrame);
        viewport()->setAutoFillBackground(false);
        setItemDelegate(new MenuItemDelegate(this));

        m_slide.setObjectName(QStringLiteral("stasisMotion"));
        m_slide.setDuration(kSlideDuration);
        m_slide.setEasingCurve(ui::easeInOut());
        connect(&m_slide, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            m_indicator = value.toRectF();
            viewport()->update();
        });
    }

    // 直接停到 row，不播滑动动画。用于刚打开和换语言重建。
    void jumpToRow(int row)
    {
        m_slide.stop();
        const QSignalBlocker blocker(this);
        setCurrentRow(row);
        m_indicator = rowRect(row);
        viewport()->update();
    }

    // 在右侧页面快照抓完之后再启动滑动，避免第一帧被抓图卡顿吃掉。
    void slideTo(int row)
    {
        m_slide.stop();
        m_slide.setStartValue(m_indicator);
        m_slide.setEndValue(rowRect(row));
        m_slide.start();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(ui::withOpacity(palette().color(QPalette::WindowText), 0.1));
        painter.drawRoundedRect(m_indicator, kMenuItemRadius, kMenuItemRadius);
        painter.end();
        QListWidget::paintEvent(event);
    }

private:
    static QRectF rowRect(int row)
    {
        return QRectF(0, qreal(row) * kMenuItemHeight, kMenuWidth - 2 * kMenuMargin, kMenuItemHeight);
    }

    QRectF m_indicator;
    QVariantAnimation m_slide;
};

} // namespace

SettingsWindow::SettingsWindow(GlobalShortcuts *globalShortcuts, CaptureHistory &history, ScreenshotArchive &archive,
                               update::Updater *updater)
    : m_globalShortcuts(globalShortcuts)
    , m_history(history)
    , m_archive(archive)
    , m_updater(updater)
{
    setAttribute(Qt::WA_DeleteOnClose);
    // 点空白处时接收焦点，正在等用户按键的框就会取消。
    setFocusPolicy(Qt::ClickFocus);
    new QShortcut(QKeySequence::Close, this, this, &QWidget::close);
    createContent();
    setMinimumHeight(kMinHeight);
    resize(sizeHint().width(), std::min(kDefaultHeight, screen()->availableGeometry().height() - kScreenMargin));
}

void SettingsWindow::createContent()
{
    setWindowTitle(tr("settings.title"));
    auto *menu = new SidebarMenu(this);
    auto *pages = new QStackedWidget(this);
    pages->setFixedWidth(kPageWidth);

    new QListWidgetItem(QIcon(QStringLiteral(":/icons/keyboard.svg")), tr("settings.shortcuts.title"), menu);
    pages->addWidget(new ShortcutsPage(m_globalShortcuts));
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/capture.svg")), tr("settings.screenshots.title"), menu);
    pages->addWidget(new CapturePage(m_history, m_archive));
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/toolbar.svg")), tr("settings.toolbar.title"), menu);
    pages->addWidget(new ToolbarPage);
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/smart-mosaic.svg")), tr("settings.mosaic.title"), menu);
    pages->addWidget(new MosaicPage);
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/record.svg")), tr("settings.recordings.title"), menu);
    pages->addWidget(new RecordingPage);
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/appearance.svg")), tr("settings.appearance.title"), menu);
    pages->addWidget(new AppearancePage);
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/general.svg")), tr("settings.general.title"), menu);
    pages->addWidget(new GeneralPage);
    m_updates = new QListWidgetItem(QIcon(QStringLiteral(":/icons/update.svg")), tr("settings.updates.title"), menu);
    pages->addWidget(new UpdatePage(m_updater));
    new QListWidgetItem(QIcon(QStringLiteral(":/icons/about.svg")), tr("settings.about.title"), menu);
    pages->addWidget(new AboutPage);
    menu->jumpToRow(0);
    connect(menu, &QListWidget::currentRowChanged, pages, [menu, pages](int row) {
        ui::crossfadeSwitch(pages, row);
        menu->slideTo(row);
    });
    m_menu = menu;

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(kMenuMargin, 0, 0, 0);
    layout->setSpacing(kMenuMargin);
    auto *menuLayout = new QVBoxLayout;
    menuLayout->setContentsMargins(0, kMenuMargin, 0, kMenuMargin);
    menuLayout->addWidget(menu);
    layout->addLayout(menuLayout);
    layout->addWidget(pages);
}

void SettingsWindow::showUpdates()
{
    m_menu->setCurrentItem(m_updates);
}

void SettingsWindow::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() != QEvent::LanguageChange)
        return;
    const int page = m_menu->currentRow();
    // 只有“语言”是下拉框，用键盘换语言时可以接着换。
    const bool choosesWithKeyboard = qobject_cast<QComboBox *>(focusWidget());
    qDeleteAll(findChildren<QWidget *>(Qt::FindDirectChildrenOnly));
    delete layout();
    createContent();
    static_cast<SidebarMenu *>(m_menu)->jumpToRow(page);
    findChild<QStackedWidget *>(Qt::FindDirectChildrenOnly)->setCurrentIndex(page);
    if (choosesWithKeyboard)
        findChild<QComboBox *>()->setFocus();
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
