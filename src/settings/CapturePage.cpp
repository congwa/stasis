#include "settings/CapturePage.h"

#include "capture/CaptureHistory.h"
#include "capture/ScreenshotArchive.h"
#include "capture/Shortcuts.h"
#include "output/ImageOutput.h"
#include "settings/PageLayout.h"
#include "ui/Alerts.h"
#include "ui/Panel.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>

namespace stasis::settings {

namespace {

// 格式的名称这一列的宽度，右边的说明上下对齐。
constexpr int kFormatNameWidth = 70;

// 怎样打开截过的图接着改，写着用户现在设置的快捷键。
QString historyHint()
{
    const Command &command = earlierCaptureCommand();
    const QKeySequence shortcut = Shortcuts::shared()->shortcut(command);
    if (shortcut.isEmpty())
        return CapturePage::tr("settings.screenshots.history.noShortcut");
    return CapturePage::tr("settings.screenshots.history.hint").arg(shortcutText(command, shortcut));
}

// 在 card 里加一行：左边是 name，右边填 1 到 max 的数量，下面是 detail。text 是数量和它前后的文字。
QSpinBox *addNumber(Card *card, const QString &name, const QString &text, int max, int value, const QString &detail)
{
    auto *row = new QWidget(card);
    auto *number = new QSpinBox(row);
    number->setRange(1, max);
    // 数量前后的文字，语言不同位置也不同。
    number->setPrefix(text.section(QStringLiteral("%1"), 0, 0));
    number->setSuffix(text.section(QStringLiteral("%1"), 1));
    number->setValue(value);
    // 输入完才生效。改小会丢掉较早的截图，输入 15 时不能先当成 1。
    number->setKeyboardTracking(false);
    QGridLayout *layout = createRowLayout(row);
    layout->setColumnStretch(0, 1);
    layout->addWidget(new QLabel(name, row), 0, 0);
    layout->addWidget(number, 0, 1);
    layout->addWidget(createDetail(detail, row), 1, 0, 1, 2);
    card->layout()->addWidget(row);
    return number;
}

} // namespace

CapturePage::CapturePage(CaptureHistory &history, ScreenshotArchive &archive)
{
    createHeader(this, tr("settings.screenshots.title"), nullptr);
    auto *content = new ScrollingContent;
    layout()->addWidget(content);
    content->contentLayout()->addWidget(createHeading(tr("settings.archive"), 1, content->widget()));
    QLabel *archiveHint = createDetail(tr("settings.archive.hint"), content->widget());
    archiveHint->setWordWrap(true);
    content->contentLayout()->addWidget(archiveHint);
    auto *archiveCard = new Card(content->widget());
    content->contentLayout()->addWidget(archiveCard);
    auto *archiveOption = new QCheckBox(tr("settings.archive.enabled"));
    archiveOption->setChecked(archive.isEnabled());
    // 旁白切换勾选框和单选按钮时没有 clicked()，这一页都用 toggled()。
    connect(archiveOption, &QCheckBox::toggled, this, [&archive](bool on) { archive.setEnabled(on); });
    addOption(archiveCard, archiveOption);
    QSpinBox *days = addNumber(archiveCard, tr("settings.archive.days"), tr("settings.archive.days.value"),
                               ScreenshotArchive::kMaxDays, archive.days(), tr("settings.archive.days.hint"));
    days->setObjectName(QStringLiteral("archiveDays"));
    connect(days, &QSpinBox::valueChanged, this, [&archive](int value) { archive.setDays(value); });
    QSpinBox *count = addNumber(archiveCard, tr("settings.screenshots.keep"), tr("settings.screenshots.keep.value"),
                                ScreenshotArchive::kMaxLimit, archive.limit(), tr("settings.archive.limit.hint"));
    count->setObjectName(QStringLiteral("archiveLimit"));
    connect(count, &QSpinBox::valueChanged, this, [&archive](int value) { archive.setLimit(value); });
    auto *clearRow = new QWidget(archiveCard);
    auto *clear = ui::createAlignedButton<QPushButton>(tr("settings.archive.clear"), clearRow);
    connect(clear, &QPushButton::clicked, this, [&archive] {
        if (ui::confirm(tr("settings.archive.clear.confirm"), tr("settings.archive.clear.detail"),
                        tr("settings.archive.clear.action")))
            archive.clear();
    });
    createRowLayout(clearRow)->addWidget(clear, 0, 0, Qt::AlignLeft);
    archiveCard->layout()->addWidget(clearRow);

    content->contentLayout()->addSpacing(kGroupSpacing);
    content->contentLayout()->addWidget(createHeading(tr("settings.screenshots.history"), 1, content->widget()));
    QLabel *hint = createDetail(historyHint(), content->widget());
    hint->setWordWrap(true);
    connect(Shortcuts::shared(), &Shortcuts::changed, hint, [hint] { hint->setText(historyHint()); });
    content->contentLayout()->addWidget(hint);
    auto *card = new Card(content->widget());
    content->contentLayout()->addWidget(card);
    QSpinBox *limit = addNumber(card, tr("settings.screenshots.keep"), tr("settings.screenshots.keep.value"),
                                CaptureHistory::kMaxLimit, history.limit(),
                                tr("settings.screenshots.keep.hint").arg(CaptureHistory::kMaxLimit));
    limit->setObjectName(QStringLiteral("historyLimit"));
    connect(limit, &QSpinBox::valueChanged, this, [&history](int value) { history.setLimit(value); });

    content->contentLayout()->addSpacing(kGroupSpacing);
    content->contentLayout()->addWidget(createHeading(tr("settings.screenshots.save"), 1, content->widget()));
    auto *saveCard = new Card(content->widget());
    content->contentLayout()->addWidget(saveCard);
    auto *directOption = new QCheckBox(tr("settings.screenshots.saveDirectly"));
    directOption->setChecked(output::savesDirectly());
    addOption(saveCard, directOption);
    auto *copiesOption = new QCheckBox(tr("settings.screenshots.saveCopies"));
    copiesOption->setChecked(output::savesCopies());
    addOption(saveCard, copiesOption);
    QLabel *directory =
        addDirectory(saveCard, tr("settings.screenshots.directory"), output::imageDirectory, output::setImageDirectory);
    directory->setObjectName("imageDirectory");
    // 两个都没有勾选时，用不到这个文件夹。
    const auto refresh = [row = directory->parentWidget()] {
        row->setEnabled(output::savesDirectly() || output::savesCopies());
    };
    refresh();
    connect(directOption, &QCheckBox::toggled, this, [refresh](bool on) {
        output::setSavesDirectly(on);
        refresh();
    });
    connect(copiesOption, &QCheckBox::toggled, this, [refresh](bool on) {
        output::setSavesCopies(on);
        refresh();
    });

    content->contentLayout()->addSpacing(kGroupSpacing);
    content->contentLayout()->addWidget(createHeading(tr("settings.screenshots.format"), 1, content->widget()));
    content->contentLayout()->addWidget(createDetail(tr("settings.screenshots.format.hint"), content->widget()));
    auto *formatCard = new Card(content->widget());
    content->contentLayout()->addWidget(formatCard);
    content->contentLayout()->addStretch();
    auto *formats = new QButtonGroup(this);
    for (const output::ImageFormat &format : output::imageFormats()) {
        auto *formatRow = new QWidget(formatCard);
        auto *button = new QRadioButton(format.name, formatRow);
        button->setFixedWidth(kFormatNameWidth);
        button->setChecked(format.suffix == output::defaultImageFormat());
        // 和“外观”里的一样，布局不把按钮四周的空白算在外面。
        button->setAttribute(Qt::WA_LayoutUsesWidgetRect);
        formats->addButton(button);
        connect(button, &QRadioButton::toggled, this, [suffix = format.suffix](bool on) {
            if (on)
                output::setDefaultImageFormat(suffix);
        });
        QGridLayout *formatLayout = createRowLayout(formatRow);
        formatLayout->setColumnStretch(1, 1);
        formatLayout->addWidget(button, 0, 0);
        formatLayout->addWidget(createDetail(tr(format.detailKey), formatRow), 0, 1);
        formatCard->layout()->addWidget(formatRow);
    }
}

} // namespace stasis::settings
