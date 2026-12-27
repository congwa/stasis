#include "collage/Document.h"

#include <algorithm>
#include <utility>

namespace stasis::collage {

void Document::select(int index)
{
    if (m_selected == index)
        return;
    m_selected = index;
    emit changed();
}

void Document::change(const Change &change)
{
    finishAdjusting();
    adjust(change);
    finishAdjusting();
}

void Document::adjust(const Change &change)
{
    if (!m_before)
        m_before = m_collage;
    m_collage = *m_before;
    change(m_collage);
    m_selected = std::min(m_selected, int(m_collage.items().size()) - 1);
    emit changed();
}

void Document::finishAdjusting()
{
    const std::optional<Collage> before = std::exchange(m_before, std::nullopt);
    if (!before || *before == m_collage)
        return;
    m_undo.append(*before);
    m_redo.clear();
    emit changed();
}

void Document::restore(QList<Collage> *from, QList<Collage> *to)
{
    finishAdjusting();
    if (from->isEmpty())
        return;
    to->append(std::exchange(m_collage, from->takeLast()));
    if (m_selected >= 0) {
        // 图片的顺序可能变了，选中的还是同一张，没有了就不选。
        const qint64 key = to->last().items()[m_selected].image.cacheKey();
        const QList<Item> &items = m_collage.items();
        const auto isSelected = [key](const Item &item) { return item.image.cacheKey() == key; };
        // 同一张图片可以加两次，位置没有变的优先。
        if (m_selected >= items.size() || !isSelected(items[m_selected])) {
            const auto found = std::ranges::find_if(items, isSelected);
            m_selected = found == items.end() ? -1 : int(found - items.begin());
        }
    }
    emit changed();
}

} // namespace stasis::collage
