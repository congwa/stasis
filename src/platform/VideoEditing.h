#pragma once

#include <QImage>
#include <QList>
#include <QSize>
#include <QString>

#include <atomic>
#include <functional>
#include <memory>

class QWidget;

namespace stasis::platform {

// 看和剪录好的 MP4。只用系统自带的功能，时间的单位都是毫秒。

// 从 start 到 end 的一段，不包括 end。
struct TimeRange {
    qint64 start = 0;
    qint64 end = 0;

    bool operator==(const TimeRange &) const = default;
};

// 正在播放的视频，销毁时停止，并放开文件。
class VideoPlayer {
public:
    virtual ~VideoPlayer() = default;
    virtual void setPlaying(bool playing) = 0;
    // 画面换成 time 时的那一帧。可以连续调用，来不及显示的会跳过。
    virtual void seek(qint64 time) = 0;
    // 播放到了哪里。还没有跳到 seek() 的位置时，返回要跳到的位置。
    virtual qint64 position() const = 0;
};

// 在 view 里显示 path 的画面，保持宽高比，四周是 view 的底色。view 要有自己的原生窗口。
// 准备好以后在主线程调用 onOpened，参数是视频的长度，打不开时是 0。
std::unique_ptr<VideoPlayer> openVideo(const QString &path, QWidget *view,
                                       std::function<void(qint64 duration)> onOpened);

// 把长度是 duration 的视频平均分成 count 段，每段取一张大约在正中的画面，能盖住 size。没有取到的是空图片。
// 要等一会儿，在后台线程调用。isCanceled 变成 true 以后很快返回，剩下的不再读。
QList<QImage> videoThumbnails(const QString &path, qint64 duration, int count, const QSize &size,
                              const std::atomic<bool> &isCanceled);

// 把声音平均分成 count 段，每段最响的地方从 0 到 1。没有声音时为空。要等一会儿，在后台线程调用，
// isCanceled 和上面一样。
QList<float> soundLevels(const QString &path, int count, const std::atomic<bool> &isCanceled);

// 正在进行的导出。没有做完就销毁时取消，之后不再调用回调，写了一半的文件也会删掉。
class VideoExport {
public:
    virtual ~VideoExport() = default;
};

// 只留下 path 里的 kept，写成新文件 target。kept 从前到后排列，互不重叠。
// 整个重新编码，参数和录屏时一样。直接复制原来的数据只能从关键帧剪开，剪掉的画面会留在文件里，别人还能取出来，
// 有的播放器也会停在不该有的画面上。
// 两个回调都在主线程调用。onProgress 的参数从 0 到 100，done 的参数是失败的原因，成功时为空，可以在里面销毁返回的对象。
std::unique_ptr<VideoExport> exportVideo(const QString &path, const QString &target, const QList<TimeRange> &kept,
                                         std::function<void(int percent)> onProgress,
                                         std::function<void(const QString &error)> done);

} // namespace stasis::platform
