#include "collage/SettingsPanel.h"

#include "collage/Document.h"
#include "ui/Alerts.h"
#include "ui/ColorControl.h"
#include "ui/Colors.h"
#include "ui/NumberField.h"
#include "ui/Panel.h"
#include "ui/ShortcutField.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>

#include <algorithm>
#include <optional>

namespace stasis::collage {

namespace {

constexpr int kMaxSide = 20000;
constexpr int kRowSpacing = 8;
// 两组设置之间，在 kRowSpacing 之外再空开的距离。
constexpr int kGroupSpacing = 12;
constexpr qreal kHintOpacity = 0.65;
constexpr qreal kHintScale = 0.9;

QLabel *createTitle(const QString &text, QWidget *parent)
{
    auto *title = new QLabel(text, parent);
    QFont font = title->font();
    font.setBold(true);
    title->setFont(font);
    return title;
}

// 较淡的一段说明。
QLabel *createHint(const QString &text, QWidget *parent)
{
    auto *hint = new QLabel(text, parent);
    hint->setWordWrap(true);
    QFont font = hint->font();
    font.setPointSizeF(font.pointSizeF() * kHintScale);
    hint->setFont(font);
    auto *effect = new QGraphicsOpacityEffect(hint);
    effect->setOpacity(kHintOpacity);
    hint->setGraphicsEffect(effect);
    return hint;
}

// 一行：左边是 name，右边是单位为像素的数字框 field。
QHBoxLayout *createRow(QWidget *name, ui::NumberField *field)
{
    auto *row = new QHBoxLayout;
    row->addWidget(name, 1);
    row->addWidget(field);
    row->addWidget(new QLabel(QStringLiteral("px")));
    return row;
}

} // namespace

SettingsPanel::SettingsPanel(Document *document, const QColorSpace &space, QWidget *parent)
    : QWidget(parent)
    , m_document(document)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(kRowSpacing);

    layout->addWidget(createTitle(tr("collage.arrangement"), this));
    m_arrangement = addChoices(
        layout,
        {tr("collage.arrangement.vertical"), tr("collage.arrangement.horizontal"), tr("collage.arrangement.free")});
    // 旁白切换按钮和勾选框时没有点击的信号，这里都用切换的信号。refresh() 改变勾选时也会发出，这时值已经一样，
    // 不算新的一步。
    connect(m_arrangement, &QButtonGroup::idToggled, this, [this](int id, bool on) {
        if (on)
            arrange(id);
    });
    m_arrangementHint = createHint({}, this);
    layout->addWidget(m_arrangementHint);
    layout->addSpacing(kGroupSpacing);

    m_alignmentGroup = new QWidget(this);
    layout->addWidget(m_alignmentGroup);
    auto *alignmentLayout = new QVBoxLayout(m_alignmentGroup);
    alignmentLayout->setContentsMargins(0, 0, 0, kGroupSpacing);
    alignmentLayout->setSpacing(kRowSpacing);
    alignmentLayout->addWidget(createTitle(tr("collage.alignment"), m_alignmentGroup));
    m_alignment = addChoices(alignmentLayout, {{}, tr("collage.alignment.center"), {}});
    connect(m_alignment, &QButtonGroup::idToggled, this, [this](int id, bool on) {
        if (on)
            m_document->change([id](Collage &collage) { collage.setAlignment(Alignment(id)); });
    });

    m_spacing = createField(QStringLiteral("spacing"), kMaxSpacing, &Collage::setSpacing);
    layout->addLayout(createRow(createTitle(tr("collage.spacing"), this), m_spacing));
    m_ownGaps = new QWidget(this);
    m_ownGapsText = createHint({}, m_ownGaps);
    m_unifyButton = ui::createAlignedButton<QPushButton>({}, m_ownGaps);
    connect(m_unifyButton, &QPushButton::clicked, this, &SettingsPanel::unifyGaps);
    auto *ownGapsLayout = new QHBoxLayout(m_ownGaps);
    ownGapsLayout->setContentsMargins(0, 0, 0, 0);
    ownGapsLayout->setSpacing(kRowSpacing);
    ownGapsLayout->addWidget(m_ownGapsText, 1);
    ownGapsLayout->addWidget(m_unifyButton);
    layout->addWidget(m_ownGaps);
    auto *snapping = ui::createAlignedButton<QCheckBox>(tr("collage.snap"), this);
    snapping->setChecked(true);
    connect(snapping, &QCheckBox::toggled, this, &SettingsPanel::snappingChanged);
    layout->addWidget(snapping);
    layout->addWidget(createHint(tr("collage.snap.hint"), this));
    layout->addSpacing(kGroupSpacing);

    layout->addWidget(createTitle(tr("collage.canvas"), this));
    m_width = createField(QStringLiteral("width"), kMaxSide, [](Collage &collage, int value) {
        collage.setCanvas(std::max(1, value), collage.height(), collage.margins());
    });
    m_height = createField(QStringLiteral("height"), kMaxSide, [](Collage &collage, int value) {
        collage.setCanvas(collage.width(), std::max(1, value), collage.margins());
    });
    m_fixesWidth = ui::createAlignedButton<QCheckBox>(tr("collage.canvas.fixedWidth"), this);
    connect(m_fixesWidth, &QCheckBox::toggled, this, [this](bool fixes) {
        m_document->change([fixes](Collage &collage) {
            const int now = collage.layOut().canvas.width();
            collage.setCanvas(fixes ? std::optional(now) : std::nullopt, collage.height(), collage.margins());
        });
    });
    m_fixesHeight = ui::createAlignedButton<QCheckBox>(tr("collage.canvas.fixedHeight"), this);
    connect(m_fixesHeight, &QCheckBox::toggled, this, [this](bool fixes) {
        m_document->change([fixes](Collage &collage) {
            const int now = collage.layOut().canvas.height();
            collage.setCanvas(collage.width(), fixes ? std::optional(now) : std::nullopt, collage.margins());
        });
    });
    layout->addLayout(createRow(m_fixesWidth, m_width));
    layout->addLayout(createRow(m_fixesHeight, m_height));
    layout->addWidget(createHint(tr("collage.canvas.hint"), this));
    layout->addSpacing(kGroupSpacing);

    layout->addWidget(createTitle(tr("collage.margins"), this));
    m_top = createMargin(QStringLiteral("top"), &QMargins::setTop);
    m_bottom = createMargin(QStringLiteral("bottom"), &QMargins::setBottom);
    m_left = createMargin(QStringLiteral("left"), &QMargins::setLeft);
    m_right = createMargin(QStringLiteral("right"), &QMargins::setRight);
    m_margins = new QGridLayout;
    m_margins->setHorizontalSpacing(kGroupSpacing);
    m_margins->setVerticalSpacing(kRowSpacing);
    m_margins->addLayout(createRow(new QLabel(tr("collage.margins.top"), this), m_top), 0, 0);
    m_margins->addLayout(createRow(new QLabel(tr("collage.margins.bottom"), this), m_bottom), 0, 1);
    m_margins->addLayout(createRow(new QLabel(tr("collage.margins.left"), this), m_left), 1, 0);
    m_margins->addLayout(createRow(new QLabel(tr("collage.margins.right"), this), m_right), 1, 1);
    layout->addLayout(m_margins);
    m_sameMargins = ui::createAlignedButton<QCheckBox>(tr("collage.margins.same"), this);
    m_sameMargins->setChecked(true);
    layout->addWidget(m_sameMargins);
    layout->addSpacing(kGroupSpacing);

    layout->addWidget(createTitle(tr("collage.background"), this));
    m_background = new ui::ColorControl(ui::fromSRgb(space), this);
    m_background->setPresets({Qt::transparent, Qt::white, Qt::black});
    connect(m_background, &ui::ColorControl::colorChanged, this, [this](const QColor &color) {
        const auto change = [&color](Collage &collage) { collage.setBackground(color); };
        // 选色面板开着时，拖动会经过很多颜色，关上以后才算一步。
        if (QApplication::activePopupWidget())
            m_document->adjust(change);
        else
            m_document->change(change);
    });
    connect(m_background, &ui::ColorControl::pickerClosed, document, &Document::finishAdjusting);
    layout->addWidget(m_background, 0, Qt::AlignLeft);
    layout->addStretch();

    connect(document, &Document::changed, this, &SettingsPanel::refresh);
    refresh();
}

int SettingsPanel::neededWidth() const
{
    return m_margins->minimumSize().width();
}

QButtonGroup *SettingsPanel::addChoices(QVBoxLayout *layout, const QStringList &names)
{
    auto *row = new QHBoxLayout;
    row->setSpacing(kRowSpacing);
    auto *choices = new QButtonGroup(this);
    for (const QString &name : names) {
        auto *button = ui::createAlignedButton<QPushButton>(name, this);
        button->setCheckable(true);
        choices->addButton(button, int(choices->buttons().size()));
        row->addWidget(button, 1);
    }
    layout->addLayout(row);
    return choices;
}

ui::NumberField *SettingsPanel::createField(const QString &name, int maximum,
                                            std::function<void(Collage &, int)> change)
{
    auto *field = new ui::NumberField(maximum, this);
    field->setObjectName(name);
    // 拖到输入框上的图片也交给窗口。
    field->setAcceptDrops(false);
    field->installEventFilter(this);
    connect(field, &ui::NumberField::valueEdited, this, [this, change](int value) {
        m_document->adjust([&change, value](Collage &collage) { change(collage, value); });
    });
    return field;
}

ui::NumberField *SettingsPanel::createMargin(const QString &name, void (QMargins::*set)(int))
{
    return createField(name, kMaxSpacing, [this, set](Collage &collage, int value) {
        QMargins margins(value, value, value, value);
        if (!m_sameMargins->isChecked()) {
            margins = collage.margins();
            (margins.*set)(value);
        }
        collage.setCanvas(collage.width(), collage.height(), margins);
    });
}

bool SettingsPanel::eventFilter(QObject *object, QEvent *event)
{
    // 输入框删空以后离开时不发出 editingFinished，所以看的是焦点。
    if (event->type() == QEvent::FocusOut)
        m_document->finishAdjusting();
    return event->type() == QEvent::ShortcutOverride
        && isForWindow(static_cast<ui::NumberField *>(object), static_cast<QKeyEvent *>(event));
}

bool SettingsPanel::isForWindow(const ui::NumberField *field, const QKeyEvent *event)
{
    // 输入框里没有东西可以复制，或者剪贴板里不是数字时，复制和粘贴的是图片。
    if (event->matches(QKeySequence::Copy))
        return !field->hasSelectedText();
    if (event->matches(QKeySequence::Paste)) {
        bool isNumber = false;
        QGuiApplication::clipboard()->text().toInt(&isNumber);
        return !isNumber;
    }
    return event->matches(QKeySequence::Undo) || event->matches(QKeySequence::Redo);
}

void SettingsPanel::arrange(int id)
{
    const Collage &collage = m_document->collage();
    if (id == int(collage.arrangement()))
        return;
    const bool toVertical = Arrangement(id) == Arrangement::Vertical;
    const QString undo = ui::shortcutText(QKeySequence(QKeySequence::Undo));
    if (Arrangement(id) != Arrangement::Free && collage.isAdjusted()
        && !ui::confirm(toVertical ? tr("collage.rearrange.vertical") : tr("collage.rearrange.horizontal"),
                        tr("collage.rearrange.detail").arg(undo),
                        toVertical ? tr("collage.rearrange.vertical.accept")
                                   : tr("collage.rearrange.horizontal.accept"))) {
        // 点的时候已经选中了，改回来。
        refresh();
        return;
    }
    m_document->change([id](Collage &collage) { collage.setArrangement(Arrangement(id)); });
}

void SettingsPanel::unifyGaps()
{
    const Collage &collage = m_document->collage();
    if (ui::confirm(tr("collage.spacing.unify.confirm").arg(collage.spacing()),
                    tr("collage.spacing.unify.detail").arg(collage.ownGaps()), tr("collage.spacing.unify.accept")))
        m_document->change(&Collage::unifyGaps);
}

void SettingsPanel::refresh()
{
    const Collage &collage = m_document->collage();
    const bool isFree = collage.arrangement() == Arrangement::Free;
    m_arrangement->button(int(collage.arrangement()))->setChecked(true);
    m_arrangementHint->setText(isFree ? tr("collage.arrangement.free.hint") : tr("collage.arrangement.hint"));

    const bool isVertical = collage.arrangement() == Arrangement::Vertical;
    m_alignmentGroup->setVisible(!isFree);
    m_alignment->button(int(Alignment::Start))
        ->setText(isVertical ? tr("collage.alignment.left") : tr("collage.alignment.top"));
    m_alignment->button(int(Alignment::End))
        ->setText(isVertical ? tr("collage.alignment.right") : tr("collage.alignment.bottom"));
    m_alignment->button(int(collage.alignment()))->setChecked(true);

    m_spacing->setEnabled(!isFree);
    m_spacing->setValue(collage.spacing());
    m_ownGapsText->setText(tr("collage.spacing.own").arg(collage.ownGaps()));
    m_unifyButton->setText(tr("collage.spacing.unify").arg(collage.spacing()));
    m_ownGaps->setVisible(!isFree && collage.ownGaps() > 0);

    const bool hasImages = !collage.items().isEmpty();
    const QSize canvas = collage.layOut().canvas;
    m_fixesWidth->setEnabled(hasImages);
    m_fixesWidth->setChecked(collage.width().has_value());
    m_width->setEnabled(hasImages && collage.width());
    m_width->setValue(collage.width().value_or(canvas.width()));
    m_fixesHeight->setEnabled(hasImages);
    m_fixesHeight->setChecked(collage.height().has_value());
    m_height->setEnabled(hasImages && collage.height());
    m_height->setValue(collage.height().value_or(canvas.height()));

    m_top->setValue(collage.margins().top());
    m_bottom->setValue(collage.margins().bottom());
    m_left->setValue(collage.margins().left());
    m_right->setValue(collage.margins().right());

    m_background->setColor(collage.background());
}

} // namespace stasis::collage
