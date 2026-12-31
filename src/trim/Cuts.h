#pragma once

#include "platform/VideoEditing.h"

#include <QList>
#include <QObject>

#include <optional>

namespace stasis::trim {

using platform::TimeRange;

// 剪掉的几段，从前到后排列，互不重叠。剪掉的开头从 0 开始，剪掉的结尾到视频的最后。
using Ranges = QList<TimeRange>;

// 一段录屏剪掉了哪些，以及撤销和重做。原来的文件不变，时间都从原来的开头算起，单位是毫秒。
class Cuts : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;

    qint64 duration() const { return m_duration; }
    void setDuration(qint64 duration);
    void reset();

    const Ranges &removed() const { return m_removed; }
    // 留下的几段。
    Ranges kept() const;
    qint64 keptDuration() const;
    // 留下的从哪里开始，到哪里结束。
    qint64 start() const;
    qint64 end() const;

    // 换成 removed，可以没有排好，也可以重叠。留下的太短时不改。连续调用时每次都从头算，到 finishAdjusting()
    // 为止是撤销的一步。
    void adjust(const Ranges &removed);
    void finishAdjusting();
    // 改一次，是撤销的一步。
    void change(const Ranges &removed);

    void undo() { restore(&m_undo, &m_redo); }
    void redo() { restore(&m_redo, &m_undo); }

signals:
    void changed();

private:
    // 换成 from 里最后的一步，现在的放进 to。
    void restore(QList<Ranges> *from, QList<Ranges> *to);

    qint64 m_duration = 0;
    Ranges m_removed;
    // 正在拖动时，开始之前剪掉的。
    std::optional<Ranges> m_before;
    QList<Ranges> m_undo;
    QList<Ranges> m_redo;
};

} // namespace stasis::trim
