#include "settings/CapturePage.h"

#include "capture/CaptureHistory.h"
#include "capture/Shortcuts.h"
#include "output/ImageOutput.h"
#include "settings/PageLayout.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QRadioButton>
#include <QSpinBox>

namespace stasis::settings {

namespace {

// 格式的名称这一列的宽度，右边的说明上下对齐。
constexpr int kFormatNameWidth = 70;

// 怎样打开历史截图，写着用户现在设置的快捷键。
QString historyHint()
{
    const Command &command = earlierCaptureCommand();
    const QKeySequence shortcut = Shortcuts::shared()->shortcut(command);
    if (shortcut.isEmpty())
        return CapturePage::tr("settings.screenshots.history.noShortcut");
    return CapturePage::tr("settings.screenshots.history.hint").arg(shortcutText(command, shortcut));
}

} // namespace

CapturePage::CapturePage(CaptureHistory &history)
{
    createHeader(this, tr("settings.screenshots.title"), nullptr);
    auto *content = new ScrollingContent;
    layout()->addWidget(content);
    content->contentLayout()->addWidget(createHeading(tr("settings.screenshots.history"), 1, content->widget()));
    QLabel *hint = createDetail(historyHint(), content->widget());
    hint->setWordWrap(true);
    connect(Shortcuts::shared(), &Shortcuts::changed, hint, [hint] { hint->setText(historyHint()); });
    content->contentLayout()->addWidget(hint);
    auto *card = new Card(content->widget());
    content->contentLayout()->addWidget(card);

    auto *row = new QWidget(card);
    auto *limit = new QSpinBox(row);
    limit->setRange(1, CaptureHistory::kMaxLimit);
    // 数量前后的文字，语言不同位置也不同。
    const QString limitText = tr("settings.screenshots.keep.value");
    limit->setPrefix(limitText.section(QStringLiteral("%1"), 0, 0));
    limit->setSuffix(limitText.section(QStringLiteral("%1"), 1));
    limit->setValue(history.limit());
    // 输入完才生效。改小会丢掉较早的历史截图，输入 15 时不能先当成 1。
    limit->setKeyboardTracking(false);
    connect(limit, &QSpinBox::valueChanged, this, [&history](int value) { history.setLimit(value); });
    QGridLayout *layout = createRowLayout(row);
    layout->setColumnStretch(0, 1);
    layout->addWidget(new QLabel(tr("settings.screenshots.keep"), row), 0, 0);
    layout->addWidget(limit, 0, 1);
    layout->addWidget(createDetail(tr("settings.screenshots.keep.hint").arg(CaptureHistory::kMaxLimit), row), 1, 0, 1,
                      2);
    card->layout()->addWidget(row);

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
    connect(directOption, &QCheckBox::clicked, this, [refresh](bool on) {
        output::setSavesDirectly(on);
        refresh();
    });
    connect(copiesOption, &QCheckBox::clicked, this, [refresh](bool on) {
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
        connect(button, &QRadioButton::clicked, this,
                [suffix = format.suffix] { output::setDefaultImageFormat(suffix); });
        QGridLayout *formatLayout = createRowLayout(formatRow);
        formatLayout->setColumnStretch(1, 1);
        formatLayout->addWidget(button, 0, 0);
        formatLayout->addWidget(createDetail(tr(format.detailKey), formatRow), 0, 1);
        formatCard->layout()->addWidget(formatRow);
    }
}

} // namespace stasis::settings
