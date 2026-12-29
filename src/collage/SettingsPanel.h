#pragma once

#include <QString>
#include <QWidget>

#include <functional>

class QButtonGroup;
class QCheckBox;
class QColorSpace;
class QGridLayout;
class QKeyEvent;
class QLabel;
class QMargins;
class QPushButton;
class QVBoxLayout;

namespace stasis::ui {
class ColorControl;
class NumberField;
} // namespace stasis::ui

namespace stasis::collage {

class Collage;
class Document;

// 拼图窗口右边的设置：排列、图片间距、画布大小、四周留白和背景颜色。
class SettingsPanel : public QWidget {
    Q_OBJECT

public:
    // space 是图片的色彩空间。
    SettingsPanel(Document *document, const QColorSpace &space, QWidget *parent);

    // 至少要多宽，四周留白的名称和数字框才放得下。
    int neededWidth() const;

signals:
    // 用户打开或关闭了自动吸附。
    void snappingChanged(bool snapping);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    // 名字是 name 的数字框，输入数值后用 change 改拼图。
    ui::NumberField *createField(const QString &name, int maximum, std::function<void(Collage &, int)> change);
    // 一边的留白，set 是 QMargins 里改这一边的函数。
    ui::NumberField *createMargin(const QString &name, void (QMargins::*set)(int));
    // 在数字框 field 里按下的 event 要不要交给整个窗口。
    static bool isForWindow(const ui::NumberField *field, const QKeyEvent *event);
    // 用户点了 button，改成 id 这种排列方式。
    void arrange(int id);
    void unifyGaps();
    // 在 layout 里加一行一样宽的按钮，同时只选中一个，按 names 的顺序从 0 开始编号。
    QButtonGroup *addChoices(QVBoxLayout *layout, const QStringList &names);
    // 拼图变了。
    void refresh();

    Document *m_document = nullptr;
    QButtonGroup *m_arrangement = nullptr;
    QLabel *m_arrangementHint = nullptr;
    // 自由排列时不显示的一组。
    QWidget *m_alignmentGroup = nullptr;
    QButtonGroup *m_alignment = nullptr;
    ui::NumberField *m_spacing = nullptr;
    // 有单独调过的间距时才显示的一行。
    QWidget *m_ownGaps = nullptr;
    QLabel *m_ownGapsText = nullptr;
    QPushButton *m_unifyButton = nullptr;
    QCheckBox *m_fixesWidth = nullptr;
    QCheckBox *m_fixesHeight = nullptr;
    ui::NumberField *m_width = nullptr;
    ui::NumberField *m_height = nullptr;
    QGridLayout *m_margins = nullptr;
    ui::NumberField *m_top = nullptr;
    ui::NumberField *m_bottom = nullptr;
    ui::NumberField *m_left = nullptr;
    ui::NumberField *m_right = nullptr;
    QCheckBox *m_sameMargins = nullptr;
    ui::ColorControl *m_background = nullptr;
};

} // namespace stasis::collage
