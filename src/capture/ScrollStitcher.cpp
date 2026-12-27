#include "capture/ScrollStitcher.h"

#include <QColorSpace>
#include <QPainter>
#include <QRectF>

#include <algorithm>
#include <cstring>
#include <ranges>
#include <utility>

namespace stasis {

namespace {

constexpr int kTileRows = 512;

// 向下取整的除法，长图往上变长时行号是负数。
int tileOf(int row)
{
    return row >= 0 ? row / kTileRows : -((-row - 1) / kTileRows) - 1;
}

} // namespace

bool ScrollStitcher::add(const QImage &frame)
{
    collage::RowPrints prints = collage::rowPrints(frame, m_top, m_bottom);
    if (isEmpty()) {
        m_start = m_top;
        m_end = m_bottom;
        paste(frame, m_top, m_bottom);
    } else if (const auto shift = collage::findShift(m_prints, prints)) {
        m_offset += *shift;
        // 除了新露出来的，再重贴半个选区：盖掉上一帧里固定在边上的底栏和悬浮按钮。
        // 不贴另外半个，那边可能有固定的导航栏。
        const int middle = (m_top + m_bottom) / 2;
        if (m_offset + m_bottom > m_end) {
            paste(frame, std::min(m_end - m_offset, middle), m_bottom);
            m_end = m_offset + m_bottom;
        } else if (m_offset + m_top < m_start) {
            paste(frame, m_top, std::max(m_start - m_offset, middle));
            m_start = m_offset + m_top;
        }
    } else if (isStill(prints)) {
        // 图片滚到以后才加载出来，换掉先截到的空白。
        for (int row = 0; row < rows(); ++row) {
            const auto line = row * collage::kPrintsPerRow;
            if (!std::equal(&prints[line], &prints[line] + collage::kPrintsPerRow, &std::as_const(m_prints)[line]))
                paste(frame, m_top + row, m_top + row + 1);
        }
    } else {
        return false;
    }
    m_last = frame;
    m_prints = std::move(prints);
    return true;
}

void ScrollStitcher::replaceImages(const std::function<void(QImage &)> &replace)
{
    replace(m_last);
    for (Tile &tile : std::views::values(m_tiles))
        replace(tile.pixels);
}

bool ScrollStitcher::isStill(const collage::RowPrints &next) const
{
    int visible = 0;
    int changed = 0;
    for (int i = 0; i < next.size(); ++i) {
        if (m_prints[i] == 0)
            continue;
        ++visible;
        changed += next[i] != m_prints[i];
    }
    return changed * 2 <= visible;
}

void ScrollStitcher::setTop(int top)
{
    const int old = std::exchange(m_top, top);
    if (isEmpty())
        return;
    paste(m_last, top, old);
    m_start = m_offset + top;
    m_prints = collage::rowPrints(m_last, m_top, m_bottom);
}

void ScrollStitcher::setBottom(int bottom)
{
    const int old = std::exchange(m_bottom, bottom);
    if (isEmpty())
        return;
    paste(m_last, old, bottom);
    m_end = m_offset + bottom;
    m_prints = collage::rowPrints(m_last, m_top, m_bottom);
}

void ScrollStitcher::paste(const QImage &frame, int from, int to)
{
    for (int row = from; row < to;) {
        const int target = m_offset + row;
        const int index = tileOf(target);
        const int first = target - index * kTileRows;
        const int count = std::min(to - row, kTileRows - first);
        Tile &tile = m_tiles[index];
        if (tile.pixels.isNull()) {
            tile.pixels = QImage(frame.width(), kTileRows, frame.format());
            tile.pixels.fill(Qt::white);
        }
        std::memcpy(tile.pixels.scanLine(first), frame.constScanLine(row), size_t(count) * frame.bytesPerLine());
        tile.thumbnail = {};
        row += count;
    }
}

QImage ScrollStitcher::image() const
{
    QImage image(size(), m_last.format());
    image.setDevicePixelRatio(m_last.devicePixelRatio());
    image.setColorSpace(m_last.colorSpace());
    for (int row = m_start; row < m_end;) {
        const int index = tileOf(row);
        const int first = row - index * kTileRows;
        const int count = std::min(m_end - row, kTileRows - first);
        std::memcpy(image.scanLine(row - m_start), m_tiles.at(index).pixels.constScanLine(first),
                    size_t(count) * image.bytesPerLine());
        row += count;
    }
    return image;
}

QImage ScrollStitcher::thumbnail(int width, qreal from, int length) const
{
    const qreal scale = qreal(width) / m_last.width();
    QImage image(width, length, m_last.format());
    image.fill(Qt::white);
    image.setColorSpace(m_last.colorSpace());
    QPainter painter(&image);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    const qreal origin = m_start + from / scale;
    for (int index = tileOf(int(origin)); index <= tileOf(m_end - 1); ++index) {
        const QRectF target(0, (index * kTileRows - origin) * scale, width, kTileRows * scale);
        if (target.top() >= length)
            break;
        const Tile &tile = m_tiles.at(index);
        if (tile.thumbnail.width() != width)
            tile.thumbnail =
                tile.pixels.scaled(target.size().toSize(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        painter.drawImage(target, tile.thumbnail);
    }
    return image;
}

} // namespace stasis
