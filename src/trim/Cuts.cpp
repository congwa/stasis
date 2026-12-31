#include "trim/Cuts.h"

#include <algorithm>
#include <numeric>
#include <utility>

namespace stasis::trim {

namespace {

// 比这更短的一段多半是手抖，精度到 0.01 秒。剪掉的不算，留下的和两边一起剪掉，单位是毫秒。
constexpr qint64 kShortestPart = 10;
// 至少留下这么长。
constexpr qint64 kShortestVideo = 50;

qint64 lengthOf(const Ranges &ranges)
{
    return std::accumulate(ranges.begin(), ranges.end(), qint64(0),
                           [](qint64 sum, const TimeRange &range) { return sum + range.end - range.start; });
}

Ranges tidied(Ranges ranges, qint64 duration)
{
    std::ranges::sort(ranges, {}, &TimeRange::start);
    Ranges result;
    for (TimeRange range : std::as_const(ranges)) {
        if (range.end - range.start < kShortestPart)
            continue;
        const qint64 previous = result.isEmpty() ? 0 : result.last().end;
        if (range.start - previous < kShortestPart)
            range.start = previous;
        if (duration - range.end < kShortestPart)
            range.end = duration;
        if (!result.isEmpty() && range.start == previous)
            result.last().end = std::max(previous, range.end);
        else
            result.append(range);
    }
    return result;
}

} // namespace

void Cuts::setDuration(qint64 duration)
{
    m_duration = duration;
    emit changed();
}

void Cuts::reset()
{
    m_duration = 0;
    m_removed.clear();
    m_before.reset();
    m_undo.clear();
    m_redo.clear();
    emit changed();
}

Ranges Cuts::kept() const
{
    Ranges result;
    qint64 position = 0;
    for (const TimeRange &range : m_removed) {
        if (range.start > position)
            result.append({position, range.start});
        position = range.end;
    }
    if (position < m_duration)
        result.append({position, m_duration});
    return result;
}

qint64 Cuts::keptDuration() const
{
    return m_duration - lengthOf(m_removed);
}

qint64 Cuts::start() const
{
    return !m_removed.isEmpty() && m_removed.first().start == 0 ? m_removed.first().end : 0;
}

qint64 Cuts::end() const
{
    return !m_removed.isEmpty() && m_removed.last().end == m_duration ? m_removed.last().start : m_duration;
}

void Cuts::adjust(const Ranges &removed)
{
    if (!m_before)
        m_before = m_removed;
    const Ranges next = tidied(removed, m_duration);
    if (m_duration - lengthOf(next) < kShortestVideo)
        return;
    m_removed = next;
    emit changed();
}

void Cuts::finishAdjusting()
{
    const std::optional<Ranges> before = std::exchange(m_before, std::nullopt);
    if (!before || *before == m_removed)
        return;
    m_undo.append(*before);
    m_redo.clear();
}

void Cuts::change(const Ranges &removed)
{
    adjust(removed);
    finishAdjusting();
}

void Cuts::restore(QList<Ranges> *from, QList<Ranges> *to)
{
    finishAdjusting();
    if (from->isEmpty())
        return;
    to->append(std::exchange(m_removed, from->takeLast()));
    emit changed();
}

} // namespace stasis::trim
