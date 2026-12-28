#pragma once

class QByteArray;
class QImage;

namespace stasis::output {

// 把 image 编码成 WebP 文件的内容，画面没有损失。内存不够时返回空的。
QByteArray encodedWebp(const QImage &image);

} // namespace stasis::output
