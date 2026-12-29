#pragma once

#include <QSize>

class QByteArray;
class QImage;

namespace stasis::output {

// SVT-AV1 一次最多编码这么大的图片，更大的分成几块。Windows 自带的软件打不开分块的 AVIF。
constexpr QSize kAvifMaxCell(16384, 8704);

// 把 image 编码成 AVIF 文件的内容，颜色稍有损失，透明的程度不变。内存不够时返回空的。
QByteArray encodedAvif(const QImage &image);

} // namespace stasis::output
