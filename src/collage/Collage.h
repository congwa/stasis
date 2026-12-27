#pragma once

#include <QColor>
#include <QImage>
#include <QList>
#include <QMargins>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QSizeF>

#include <optional>

namespace stasis::collage {

// 图片之间和四周最多留这么宽，单位是画布的像素。
inline constexpr int kMaxSpacing = 1000;

enum class Arrangement {
    Vertical,
    Horizontal,
    // 位置和大小由用户决定，可以重叠，后面的图片在上面。
    Free,
};

// 纵向或横向排列时，比最宽的窄、比最高的矮的图片放在哪里。
enum class Alignment {
    // 纵向的靠左，横向的靠上。
    Start,
    Center,
    // 纵向的靠右，横向的靠下。
    End,
};

// 拼图里的一张图片。
struct Item {
    // 和截图一样的 32 位像素，全部图片用同一个色彩空间。
    QImage image;
    // 和下一张图片之间的距离，单独调过时才有，没有时用统一的间距。
    std::optional<int> gap;
    // 自由排列时的位置和大小，从外边距以内的左上角算起，单位是画布的像素。
    QRect place;

    bool operator==(const Item &) const = default;
};

// item.place 取整以前的大小。没有拉伸过的图片保持原来的长宽比，反复缩小再放大也不会变形。
QSizeF exactSize(const Item &item);

// 拼好以后的样子，单位是画布的像素。
struct Layout {
    QSize canvas = {0, 0};
    // 每张图片在画布上的位置。
    QList<QRect> places;
    // Item::place 的原点在画布上的位置。
    QPoint origin;
};

// 一张拼图的全部内容。整个复制一份就是撤销的一步，图片的像素是共用的。
class Collage {
public:
    const QList<Item> &items() const { return m_items; }
    Arrangement arrangement() const { return m_arrangement; }
    Alignment alignment() const { return m_alignment; }
    int spacing() const { return m_spacing; }
    // 固定的画布尺寸，没有固定时为空，跟着图片变。
    std::optional<int> width() const { return m_width; }
    std::optional<int> height() const { return m_height; }
    QMargins margins() const { return m_margins; }
    QColor background() const { return m_background; }

    // 加在最后面。自由排列时，放在已有图片的下面；固定了的方向放在正中，不超出画布。
    void add(const QList<QImage> &images);
    void remove(qsizetype index) { m_items.removeAt(index); }
    // 换到 to，中间的图片依次让位，单独调过的缝隙留在原来的位置。
    void move(qsizetype from, qsizetype to);
    // 用 joined 代替 index 和它后面的一张。
    void join(qsizetype index, const QImage &joined);
    // 换成自由排列时，图片留在现在的位置。
    void setArrangement(Arrangement arrangement);
    // 选了现在的排列方式以后，用户有没有动手调过。换成别的排列方式会打乱调好的样子。
    bool isAdjusted() const { return m_isAdjusted; }

    void setAlignment(Alignment alignment);

    // 统一的间距。单独调过的缝隙不变。
    void setSpacing(int spacing);
    // 单独调 index 和下一张图片之间的距离。和统一的间距一样时，之后跟着统一的间距变。
    void setGap(qsizetype index, int gap);
    int gapAfter(qsizetype index) const { return m_items[index].gap.value_or(m_spacing); }
    // 有几处和统一的间距不一样。
    int ownGaps() const;
    // 单独调过的缝隙也改成统一的间距。
    void unifyGaps();

    // 固定了尺寸时，全部图片按同一个比例缩放到放得下，放在正中，不变形。
    void setCanvas(std::optional<int> width, std::optional<int> height, const QMargins &margins);
    // 可以是透明的。
    void setBackground(const QColor &background) { m_background = background; }
    // 自由排列时图片的位置和大小。
    void setPlace(qsizetype index, const QRect &place);

    // 没有图片时尺寸是 0。
    Layout layOut() const;
    // 导出的图片。至少要有一张图片。
    QImage render() const;

    bool operator==(const Collage &) const = default;

private:
    // 从上到下排成一列。横向的先把宽和高对调，排好以后再换回来。
    Layout stack() const;
    Layout layOutFreely() const;
    // 固定的画布在外边距以内的大小，没有固定的方向是 0。
    QSize fixedInside() const;

    QList<Item> m_items;
    Arrangement m_arrangement = Arrangement::Vertical;
    Alignment m_alignment = Alignment::Start;
    int m_spacing = 0;
    std::optional<int> m_width;
    std::optional<int> m_height;
    QMargins m_margins;
    QColor m_background = Qt::white;
    bool m_isAdjusted = false;
};

} // namespace stasis::collage
