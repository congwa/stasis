#include "collage/Overlap.h"

#include <QColorSpace>
#include <QHash>
#include <QPainter>
#include <QTransform>

#include <algorithm>
#include <cstring>
#include <functional>
#include <numeric>
#include <tuple>
#include <utility>

namespace stasis::collage {

namespace {

// 找移动的距离时，新画面里每隔几行取一行去旧画面里找。
constexpr int kSampleStep = 4;
// 得票最多的几个距离再逐行核对。
constexpr int kCandidates = 8;
// 至少有这么多格对得上才算移动过，少了可能是巧合。
constexpr int kMinMatches = 32;

// next 的第一行放在 last 的第 shift 行时有多吻合，依次比较：对得上的比例，能不能合成，重叠了多少行。
// 每几行重复一次的页面，错开几行也全都对得上，一张会像是在另一张里面，这时选能合成的。
// 这三项都和两张的先后无关，所以换了先后，能不能合成的结论不变。
std::tuple<double, bool, int> fit(const RowPrints &last, const RowPrints &next, int shift)
{
    const int lastRows = int(last.size()) / kPrintsPerRow;
    const int nextRows = int(next.size()) / kPrintsPerRow;
    const int top = std::max(-shift, 0);
    const int bottom = std::min(nextRows, lastRows - shift);
    int matched = 0;
    int compared = 0;
    for (int i = top * kPrintsPerRow; i < bottom * kPrintsPerRow; ++i) {
        const size_t print = last[i + shift * kPrintsPerRow];
        if (next[i] == 0 && print == 0)
            continue;
        matched += next[i] == print;
        ++compared;
    }
    const int rows = bottom - top;
    return {double(matched) / compared, rows < std::min(lastRows, nextRows), rows};
}

std::optional<Overlap> findOverlap(QImage before, QImage after, Qt::Orientation direction)
{
    RowPrints beforePrints = rowPrints(before, 0, before.height());
    RowPrints afterPrints = rowPrints(after, 0, after.height());
    std::optional<int> shift = findShift(beforePrints, afterPrints);
    // findShift 只在后一张里隔几行取样。每行都差不多的页面，反过来找到的位置可能不同，选更吻合的。
    if (const auto back = findShift(afterPrints, beforePrints);
        back && (!shift || fit(beforePrints, afterPrints, -*back) > fit(beforePrints, afterPrints, *shift)))
        shift = -*back;
    if (!shift)
        return std::nullopt;
    if (*shift < 0) {
        std::swap(before, after);
        std::swap(beforePrints, afterPrints);
        shift = -*shift;
    }
    // 一张完全在另一张里面，合成以后没有变长。
    if (*shift + after.height() <= before.height())
        return std::nullopt;

    // 相同的格子各在哪一行。从正中间的一格接上，before 底部和 after 顶部固定的栏才不会留在中间。
    QList<int> matches;
    for (int i = 0; i < (before.height() - *shift) * kPrintsPerRow; ++i) {
        if (afterPrints[i] != 0 && afterPrints[i] == beforePrints[i + *shift * kPrintsPerRow])
            matches.append(i / kPrintsPerRow);
    }
    return Overlap{direction, before, after, *shift, matches[matches.size() / 2]};
}

} // namespace

RowPrints rowPrints(const QImage &image, int top, int bottom)
{
    RowPrints prints((bottom - top) * kPrintsPerRow);
    size_t *print = prints.data();
    const int width = image.width();
    for (int y = top; y < bottom; ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int column = 0; column < kPrintsPerRow; ++column, ++print) {
            const int left = width * column / kPrintsPerRow;
            const int count = width * (column + 1) / kPrintsPerRow - left;
            const QRgb *cell = line + left;
            // 和错开一个像素的自己相同，就是只有一种颜色。
            const bool plain = count < 2 || std::memcmp(cell, cell + 1, (count - 1) * sizeof(QRgb)) == 0;
            *print = plain ? 0 : qHashBits(cell, count * sizeof(QRgb), column);
        }
    }
    return prints;
}

std::optional<int> findShift(const RowPrints &last, const RowPrints &next)
{
    const int lastRows = int(last.size()) / kPrintsPerRow;
    const int nextRows = int(next.size()) / kPrintsPerRow;
    // 没有变的格子可能是固定的侧栏，也可能根本没有滚动，都不能说明移动了多少。
    const auto isStill = [&](int i) { return i < last.size() && next[i] == last[i]; };
    QHash<size_t, int> samples;
    samples.reserve(nextRows / kSampleStep * kPrintsPerRow);
    for (int row = 0; row < nextRows; row += kSampleStep) {
        for (int i = row * kPrintsPerRow; i < (row + 1) * kPrintsPerRow; ++i) {
            if (next[i] != 0 && !isStill(i))
                samples.tryEmplace(next[i], row);
        }
    }
    if (samples.isEmpty())
        return std::nullopt;

    // 每找到一处同样的内容，就给它移动的距离投一票。下标是距离加 nextRows。
    QList<int> votes(lastRows + nextRows);
    for (int i = 0; i < last.size(); ++i) {
        if (last[i] == 0)
            continue;
        if (const auto sample = samples.constFind(last[i]); sample != samples.cend())
            ++votes[i / kPrintsPerRow - *sample + nextRows];
    }
    QList<int> candidates(votes.size());
    std::iota(candidates.begin(), candidates.end(), 0);
    const auto end = candidates.begin() + std::min<qsizetype>(kCandidates, candidates.size());
    std::ranges::partial_sort(candidates, end, std::greater(), [&](int index) { return votes[index]; });
    candidates.erase(end, candidates.end());

    std::optional<int> best;
    // 移动 shift 以后对得上的比例。至少要有四分之一对得上，否则只是页面里有一小块东西在动。
    double bestRatio = 0.25;
    for (const int index : std::as_const(candidates)) {
        const int shift = index - nextRows;
        int matched = 0;
        int compared = 0;
        const int lastCell = std::min(nextRows, lastRows - shift) * kPrintsPerRow;
        for (int i = std::max(-shift, 0) * kPrintsPerRow; i < lastCell; ++i) {
            // 移动前后、原地不动都一样的内容，比如表格的竖线，说明不了什么。
            const bool moved = next[i] == last[i + shift * kPrintsPerRow];
            if (next[i] == 0 || (moved && isStill(i)))
                continue;
            matched += moved;
            ++compared;
        }
        if (matched >= kMinMatches && matched > bestRatio * compared) {
            best = shift;
            bestRatio = double(matched) / compared;
        }
    }
    return best;
}

std::optional<Overlap> findOverlap(const QImage &first, const QImage &second)
{
    if (first.width() == second.width()) {
        if (auto overlap = findOverlap(first, second, Qt::Vertical))
            return overlap;
    }
    if (first.height() != second.height())
        return std::nullopt;
    // 左边转到上面。
    const QTransform turn = QTransform().rotate(90);
    return findOverlap(first.transformed(turn), second.transformed(turn), Qt::Horizontal);
}

QImage join(const Overlap &overlap)
{
    const auto &[direction, before, after, shift, cut] = overlap;
    QImage image(before.width(), shift + after.height(), before.hasAlphaChannel() ? before.format() : after.format());
    image.setColorSpace(before.colorSpace());
    image.setDotsPerMeterX(before.dotsPerMeterX());
    image.setDotsPerMeterY(before.dotsPerMeterY());
    QPainter painter(&image);
    // 半透明的部分也直接替换，不和下面的混合。
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.drawImage(0, 0, before);
    painter.drawImage(0, shift + cut, after, 0, cut);
    painter.end();
    return direction == Qt::Vertical ? image : image.transformed(QTransform().rotate(-90));
}

} // namespace stasis::collage
