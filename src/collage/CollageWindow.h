#pragma once

#include "collage/Collage.h"

#include <QColorSpace>
#include <QHash>
#include <QImage>
#include <QKeySequence>
#include <QList>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <utility>

class QAction;
class QHBoxLayout;
class QLabel;
class QLayout;
class QMimeData;
class QPushButton;
class QShortcut;

namespace stasis::ui {
class DropHint;
}

namespace stasis::collage {

class Canvas;
class Document;
class ImageList;

// 打开拼图窗口，加入 images。已经开着时切换到它，images 加在最后面。
void showCollage(const QList<QImage> &images = {});

// 关闭拼图窗口，没有保存的先问用户。用户不想关时返回 false，没有打开时返回 true。
bool closeCollage();

class CollageWindow;

// 拼图窗口，没有打开时为空。
CollageWindow *collageWindow();

// 拼图窗口：左边是图片列表，中间是画布，右边是设置。关闭后自动销毁，拼图不保留。
class CollageWindow : public QWidget {
    Q_OBJECT

public:
    CollageWindow();

    // 加在最后面，选中最后一张。是撤销的一步。
    void add(const QList<QImage> &images);
    // 最小化了的先恢复。
    void bringToFront();

protected:
    bool event(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    // 两张图片的 cacheKey()，不分先后。
    using Pair = std::pair<qint64, qint64>;

    QLayout *createLeftSide();
    QLayout *createMiddle();
    QLayout *createRightSide();
    // 画布下面的一个按钮。
    QAction *addButton(QHBoxLayout *layout, const QString &icon, const QString &name,
                       const QList<QKeySequence> &shortcuts = {});
    void chooseFiles();
    // 粘贴或拖进来的内容。
    void addFrom(const QMimeData &mimeData);
    // images 是从 paths 里读出来的，没有读出来的是空的。
    void addRead(const QStringList &paths, QList<QImage> images);

    // 拼图或者选中的图片变了。
    void refresh();
    void updateExportNames();
    void copy();
    // 用户取消了，或者没有存成时返回 false。
    bool save();
    // 可以关闭了。没有保存的先问用户。
    bool confirmClose();

    // 第 index 张和它后面的一张。
    Pair pairAt(int index) const;
    bool canJoin(int index);
    // 更新列表里的“合成一张”和画布上方的提示。有几对能合成时，提示最前面的。
    void updateJoins();
    // 第 index 张和它后面的一张合成一张。
    void joinAt(int index);
    void dismissSuggestion();

    const QColorSpace m_colorSpace;
    Document *m_document = nullptr;
    ImageList *m_list = nullptr;
    Canvas *m_canvas = nullptr;
    QAction *m_undoAction = nullptr;
    QAction *m_redoAction = nullptr;
    QShortcut *m_removeShortcut = nullptr;
    QLabel *m_size = nullptr;
    QPushButton *m_copyButton = nullptr;
    QPushButton *m_saveButton = nullptr;
    // 按钮上显示着“已复制”“已保存”。
    QTimer m_doneTimer;
    // 上一次保存的样子。
    Collage m_saved;
    // 拖进来的内容能接收时，盖住整个窗口。
    ui::DropHint *m_dropHint = nullptr;

    QHash<Pair, bool> m_canJoin;
    // 用户点了“先不用”，不再提示。
    QSet<Pair> m_dismissed;
    // 提示的是哪一张和它后面的一张。
    int m_suggested = 0;
    int m_rightWidth = 0;
    QWidget *m_suggestion = nullptr;
    QLabel *m_suggestionText = nullptr;
};

} // namespace stasis::collage
