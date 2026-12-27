#pragma once

#include "collage/Collage.h"

#include <QList>
#include <QObject>

#include <functional>
#include <optional>

namespace stasis::collage {

// 正在编辑的拼图，以及选中的图片、撤销和重做。画布、图片列表和设置都从这里读，都通过这里改。
class Document : public QObject {
    Q_OBJECT

public:
    using Change = std::function<void(Collage &collage)>;

    using QObject::QObject;

    const Collage &collage() const { return m_collage; }

    // 选中的是第几张，没有选中时是 -1。不算在撤销里。
    int selected() const { return m_selected; }
    void select(int index);

    // 改一次，是撤销的一步。
    void change(const Change &change);
    // 连续地改，比如拖动时每移动一下，或者在输入框里每输入一个数字。每次都从开始调整之前的拼图改起，
    // 到 finishAdjusting() 为止合成撤销的一步，没有变化时不算一步。
    void adjust(const Change &change);
    void finishAdjusting();
    bool isAdjusting() const { return m_before.has_value(); }
    // 开始调整之前的拼图，没有在调整时是现在的。
    const Collage &beforeAdjusting() const { return m_before ? *m_before : m_collage; }

    bool canUndo() const { return !m_undo.isEmpty() || beforeAdjusting() != m_collage; }
    bool canRedo() const { return !m_redo.isEmpty(); }
    void undo() { restore(&m_undo, &m_redo); }
    void redo() { restore(&m_redo, &m_undo); }

signals:
    // 拼图或者选中的图片变了。
    void changed();

private:
    // 换成 from 里最后的一步，现在的放进 to。
    void restore(QList<Collage> *from, QList<Collage> *to);

    Collage m_collage;
    // 正在连续调整时，开始之前的拼图。
    std::optional<Collage> m_before;
    QList<Collage> m_undo;
    QList<Collage> m_redo;
    int m_selected = -1;
};

} // namespace stasis::collage
