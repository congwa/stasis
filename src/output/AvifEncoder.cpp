#include "output/AvifEncoder.h"

#include <QColorSpace>
#include <QDataStream>
#include <QIODevice>
#include <QImage>

#include <avif/avif.h>

#include <algorithm>
#include <cstring>
#include <memory>
#include <vector>

namespace stasis::output {

namespace {

// 数字越大越清楚，文件也越大。截图里的文字仍然清楚，照片比 JPG 小一半以上。
constexpr int kQuality = 68;
// 数字越小压缩得越好，编码越慢。5K 全屏的截图不到 1 秒。
constexpr int kSpeed = 6;

using AvifImage = std::unique_ptr<avifImage, decltype(&avifImageDestroy)>;

const uint8_t *bytes(const QByteArray &data)
{
    return reinterpret_cast<const uint8_t *>(data.constData());
}

// 用 Exif 记录每厘米有多少像素，其他软件按它决定图片显示多大。
QByteArray resolutionExif(const QImage &image)
{
    QByteArray exif;
    QDataStream stream(&exif, QIODevice::WriteOnly);
    // 高位在前，第一组从第 8 个字节开始，有 3 项。每项是编号、类型、数量，和内容或者内容的位置。
    stream << quint32(0x4d4d002a) << quint32(8) << quint16(3);
    // 横向和纵向的像素密度，都是分数。
    stream << quint16(0x011a) << quint16(5) << quint32(1) << quint32(50);
    stream << quint16(0x011b) << quint16(5) << quint32(1) << quint32(58);
    // 单位是厘米。
    stream << quint16(0x0128) << quint16(3) << quint32(1) << quint16(3) << quint16(0);
    // 后面没有别的组。
    stream << quint32(0);
    stream << quint32(image.dotsPerMeterX()) << quint32(100);
    stream << quint32(image.dotsPerMeterY()) << quint32(100);
    return exif;
}

// image 里 area 的部分。area 比 image 多出一列或一行时，把最后一列或一行再写一遍。
QImage partOf(const QImage &image, const QRect &area)
{
    QImage part = image.copy(area).convertToFormat(QImage::Format_ARGB32);
    const QSize inside = area.intersected(image.rect()).size();
    for (int y = 0; y < inside.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(part.scanLine(y));
        line[area.width() - 1] = line[inside.width() - 1];
    }
    std::memmove(part.scanLine(area.height() - 1), part.constScanLine(inside.height() - 1),
                 size_t(part.bytesPerLine()));
    return part;
}

// total 除以 part，有余数时进一。
int dividedUp(int total, int part)
{
    return (total + part - 1) / part;
}

} // namespace

QByteArray encodedAvif(const QImage &image)
{
    const int columns = dividedUp(image.width(), kAvifMaxCell.width());
    const int rows = dividedUp(image.height(), kAvifMaxCell.height());
    QSize size = image.size();
    QSize cell = size;
    if (columns * rows > 1) {
        // 每 2×2 个像素共用一个颜色，所以分块时整张和每块的宽和高都要是双数。只有最后一块可以小一些。
        size = QSize(dividedUp(size.width(), 2), dividedUp(size.height(), 2)) * 2;
        cell = QSize(dividedUp(size.width(), columns * 2), dividedUp(size.height(), rows * 2)) * 2;
    }

    const QByteArray profile = image.colorSpace().iccProfile();
    const QByteArray exif = resolutionExif(image);
    bool isOk = true;
    std::vector<AvifImage> cells;
    std::vector<const avifImage *> cellPointers;
    for (int y = 0; y < size.height(); y += cell.height()) {
        for (int x = 0; x < size.width(); x += cell.width()) {
            const QRect area = QRect({x, y}, cell).intersected(QRect({}, size));
            QImage part = partOf(image, area);
            AvifImage &target = cells.emplace_back(
                avifImageCreate(uint32_t(area.width()), uint32_t(area.height()), 8, AVIF_PIXEL_FORMAT_YUV420),
                &avifImageDestroy);
            target->matrixCoefficients = AVIF_MATRIX_COEFFICIENTS_BT709;
            avifRGBImage pixels;
            avifRGBImageSetDefaults(&pixels, target.get());
            pixels.format = AVIF_RGB_FORMAT_BGRA;
            pixels.pixels = part.bits();
            pixels.rowBytes = uint32_t(part.bytesPerLine());
            isOk = isOk
                && avifImageSetProfileICC(target.get(), bytes(profile), size_t(profile.size())) == AVIF_RESULT_OK
                && avifImageSetMetadataExif(target.get(), bytes(exif), size_t(exif.size())) == AVIF_RESULT_OK
                && avifImageRGBToYUV(target.get(), &pixels) == AVIF_RESULT_OK;
            cellPointers.push_back(target.get());
        }
    }

    const std::unique_ptr<avifEncoder, decltype(&avifEncoderDestroy)> encoder(avifEncoderCreate(), &avifEncoderDestroy);
    encoder->quality = kQuality;
    encoder->qualityAlpha = AVIF_QUALITY_LOSSLESS;
    encoder->speed = kSpeed;
    // SVT-AV1 按处理器的核数决定同时用几个线程。
    encoder->maxThreads = 0;
    QByteArray data;
    avifRWData file = AVIF_DATA_EMPTY;
    if (isOk
        && avifEncoderAddImageGrid(encoder.get(), uint32_t(columns), uint32_t(rows), cellPointers.data(),
                                   AVIF_ADD_IMAGE_FLAG_SINGLE)
            == AVIF_RESULT_OK
        && avifEncoderFinish(encoder.get(), &file) == AVIF_RESULT_OK)
        data = QByteArray(reinterpret_cast<const char *>(file.data), qsizetype(file.size));
    avifRWDataFree(&file);
    return data;
}

} // namespace stasis::output
