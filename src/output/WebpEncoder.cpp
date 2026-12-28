#include "output/WebpEncoder.h"

#include <QColorSpace>
#include <QDeadlineTimer>
#include <QImage>
#include <QtConcurrentRun>

#include <webp/encode.h>
#include <webp/mux.h>

namespace stasis::output {

namespace {

// 压缩得多仔细，画面都没有损失。
struct Effort {
    // 用多复杂的算法，0 最快。
    int method;
    // 花多少力气查找重复的内容，0 最快。
    float quality;
};

// 文字和纯色多的 5K 截图约 0.3 秒，照片多的约 5 秒。
constexpr Effort kThorough{4, 70};
// 5K 截图都不到 0.5 秒。照片多的文件只大一成左右，文字多的会大好几倍。
constexpr Effort kFast{0, 0};
constexpr int kThoroughMilliseconds = 2000;

// 压缩 32 位的 image，到 deadline 还没有压缩完就停下，返回空的。
QByteArray compressed(const QImage &image, const Effort &effort, QDeadlineTimer deadline)
{
    WebPConfig config;
    WebPConfigInit(&config);
    config.lossless = 1;
    config.method = effort.method;
    config.quality = effort.quality;

    QByteArray data;
    WebPPicture picture;
    WebPPictureInit(&picture);
    picture.use_argb = 1;
    picture.width = image.width();
    picture.height = image.height();
    picture.custom_ptr = &data;
    picture.writer = [](const uint8_t *bytes, size_t size, const WebPPicture *current) {
        static_cast<QByteArray *>(current->custom_ptr)->append(reinterpret_cast<const char *>(bytes), qsizetype(size));
        return 1;
    };
    picture.user_data = &deadline;
    picture.progress_hook = [](int, const WebPPicture *current) {
        return int(!static_cast<const QDeadlineTimer *>(current->user_data)->hasExpired());
    };
    const bool isFinished =
        WebPPictureImportBGRA(&picture, image.constBits(), int(image.bytesPerLine())) && WebPEncode(&config, &picture);
    WebPPictureFree(&picture);
    return isFinished ? data : QByteArray();
}

WebPData webpData(const QByteArray &data)
{
    return {reinterpret_cast<const uint8_t *>(data.constData()), size_t(data.size())};
}

} // namespace

QByteArray encodedWebp(const QImage &image)
{
    // 事先看不出仔细压缩要多久，所以两种同时开始，仔细的没能按时完成时用快的。
    const QImage pixels = image.convertToFormat(QImage::Format_ARGB32);
    const QFuture<QByteArray> fast = QtConcurrent::run(compressed, pixels, kFast, QDeadlineTimer::Forever);
    QByteArray data = compressed(pixels, kThorough, QDeadlineTimer(kThoroughMilliseconds));
    if (data.isEmpty())
        data = fast.result();

    // 压缩好的图片里没有色彩空间，要另外写进文件。
    const QByteArray profile = image.colorSpace().iccProfile();
    const WebPData imageData = webpData(data);
    const WebPData profileData = webpData(profile);
    WebPMux *mux = WebPMuxNew();
    WebPMuxSetImage(mux, &imageData, 0);
    WebPMuxSetChunk(mux, "ICCP", &profileData, 0);
    WebPData file{};
    WebPMuxAssemble(mux, &file);
    WebPMuxDelete(mux);
    const QByteArray result(reinterpret_cast<const char *>(file.bytes), qsizetype(file.size));
    WebPDataClear(&file);
    return result;
}

} // namespace stasis::output
