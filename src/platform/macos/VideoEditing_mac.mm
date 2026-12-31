#include "platform/VideoEditing.h"

#include "platform/macos/Mp4Settings.h"

#include <QColorSpace>
#include <QFile>
#include <QWidget>

#import <AVFoundation/AVFoundation.h>
#import <AppKit/AppKit.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <optional>
#include <utility>

namespace {

using stasis::platform::TimeRange;

CMTime toTime(qint64 milliseconds)
{
    return CMTimeMake(milliseconds, 1000);
}

qint64 toMilliseconds(CMTime time)
{
    return CMTIME_IS_NUMERIC(time) ? qint64(CMTimeGetSeconds(time) * 1000) : 0;
}

AVURLAsset *openAsset(const QString &path)
{
    return [AVURLAsset URLAssetWithURL:[NSURL fileURLWithPath:path.toNSString()]
                               options:@{
                                   AVURLAssetPreferPreciseDurationAndTimingKey : @YES
                               }];
}

// 在后台线程等系统做完。start 收到一个 block，做完时调用它。
void waitFor(const std::function<void(dispatch_block_t done)> &start)
{
    const dispatch_semaphore_t finished = dispatch_semaphore_create(0);
    start(^{ dispatch_semaphore_signal(finished); });
    dispatch_semaphore_wait(finished, DISPATCH_TIME_FOREVER);
}

// 录屏里画面和声音最多各有一条，没有时返回 nil。在后台线程调用。
AVAssetTrack *trackOf(AVAsset *asset, AVMediaType type)
{
    AVAssetTrack *track = nil;
    waitFor([asset, type, &track](dispatch_block_t done) {
        AVAssetTrack *__strong *result = &track;
        [asset loadTracksWithMediaType:type
                     completionHandler:^(NSArray<AVAssetTrack *> *tracks, NSError *) {
                         *result = tracks.firstObject;
                         done();
                     }];
    });
    return track;
}

} // namespace

// 显示视频画面的视图，大小跟着所在的窗口变。
@interface StasisVideoView : NSView
- (instancetype)initWithPath:(const QString &)path
                      parent:(NSView *)parent
                    onOpened:(std::function<void(qint64)>)onOpened;
- (void)setPlaying:(BOOL)playing;
- (void)seek:(qint64)time;
- (qint64)position;
- (void)close;
@end

@implementation StasisVideoView {
    AVPlayer *_player;
    std::function<void(qint64)> _onOpened;
    // 正在跳到哪里，没有在跳时为空。
    std::optional<qint64> _target;
    // 跳到以后，还要再跳到哪里。
    std::optional<qint64> _next;
}

- (instancetype)initWithPath:(const QString &)path
                      parent:(NSView *)parent
                    onOpened:(std::function<void(qint64)>)onOpened
{
    self = [super initWithFrame:parent.bounds];
    _onOpened = std::move(onOpened);
    _player = [AVPlayer playerWithPlayerItem:[AVPlayerItem playerItemWithAsset:openAsset(path)
                                                  automaticallyLoadedAssetKeys:@[ @"duration", @"tracks" ]]];
    AVPlayerLayer *layer = [AVPlayerLayer playerLayerWithPlayer:_player];
    layer.videoGravity = AVLayerVideoGravityResizeAspect;
    self.layer = layer;
    self.wantsLayer = YES;
    self.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [parent addSubview:self];
    [_player addObserver:self forKeyPath:@"currentItem.status" options:NSKeyValueObservingOptionInitial context:nil];
    return self;
}

// 鼠标由 Qt 的窗口处理。
- (NSView *)hitTest:(NSPoint)point
{
    return nil;
}

- (void)observeValueForKeyPath:(NSString *)keyPath
                      ofObject:(id)object
                        change:(NSDictionary *)change
                       context:(void *)context
{
    dispatch_async(dispatch_get_main_queue(), ^{ [self reportOpened]; });
}

- (void)reportOpened
{
    AVPlayerItem *item = _player.currentItem;
    if (!_onOpened || !item || item.status == AVPlayerItemStatusUnknown)
        return;
    const bool isReady = item.status == AVPlayerItemStatusReadyToPlay;
    std::exchange(_onOpened, nullptr)(isReady ? toMilliseconds(item.duration) : 0);
}

- (void)setPlaying:(BOOL)playing
{
    if (playing)
        [_player play];
    else
        [_player pause];
}

- (void)seek:(qint64)time
{
    // 每次都打断上一次时，拖动中一直等不到画面，所以跳完再跳。
    if (_target) {
        _next = time;
        return;
    }
    _target = time;
    __weak StasisVideoView *weakSelf = self;
    [_player seekToTime:toTime(time)
          toleranceBefore:kCMTimeZero
           toleranceAfter:kCMTimeZero
        completionHandler:^(BOOL) { dispatch_async(dispatch_get_main_queue(), ^{ [weakSelf finishSeeking]; }); }];
}

- (void)finishSeeking
{
    _target.reset();
    if (const auto next = std::exchange(_next, std::nullopt))
        [self seek:*next];
}

- (qint64)position
{
    if (_next)
        return *_next;
    return _target ? *_target : toMilliseconds(_player.currentTime);
}

- (void)close
{
    _onOpened = nullptr;
    [_player removeObserver:self forKeyPath:@"currentItem.status"];
    [_player replaceCurrentItemWithPlayerItem:nil];
    [self removeFromSuperview];
}

@end

namespace stasis::platform {

namespace {

class SystemPlayer : public VideoPlayer {
public:
    explicit SystemPlayer(StasisVideoView *view)
        : m_view(view)
    {
    }
    ~SystemPlayer() override { [m_view close]; }

    void setPlaying(bool playing) override { [m_view setPlaying:playing]; }
    void seek(qint64 time) override { [m_view seek:time]; }
    qint64 position() const override { return [m_view position]; }

private:
    StasisVideoView *m_view;
};

QImage toImage(CGImageRef source)
{
    QImage image(int(CGImageGetWidth(source)), int(CGImageGetHeight(source)), QImage::Format_RGB32);
    CGColorSpaceRef colorSpace = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef context = CGBitmapContextCreate(image.bits(), size_t(image.width()), size_t(image.height()), 8,
                                                 size_t(image.bytesPerLine()), colorSpace,
                                                 CGBitmapInfo(kCGImageAlphaNoneSkipFirst) | kCGBitmapByteOrder32Little);
    CGContextDrawImage(context, CGRectMake(0, 0, image.width(), image.height()), source);
    CGContextRelease(context);
    CGColorSpaceRelease(colorSpace);
    image.setColorSpace(QColorSpace::SRgb);
    return image;
}

// 导出的过程，都在同一个后台线程里。
class Exporter {
public:
    Exporter(const QString &path, const QString &target, const QList<TimeRange> &kept)
        : m_path(path)
        , m_target(target)
        , m_kept(kept)
    {
    }

    // 返回失败的原因，成功时为空。取消时也是空的，target 已经删掉。
    QString run(const std::atomic<bool> &isCanceled, const std::function<void(int)> &onProgress)
    {
        AVAsset *kept = keptParts();
        AVAssetTrack *video = m_error ? nil : trackOf(kept, AVMediaTypeVideo);
        AVAssetTrack *audio = m_error ? nil : trackOf(kept, AVMediaTypeAudio);
        if (!video)
            return reason();
        NSError *error = nil;
        m_reader = [AVAssetReader assetReaderWithAsset:kept error:&error];
        m_writer = [AVAssetWriter assetWriterWithURL:[NSURL fileURLWithPath:m_target.toNSString()]
                                            fileType:AVFileTypeMPEG4
                                               error:m_reader ? &error : nil];
        if (!m_reader || !m_writer) {
            m_error = error;
            return reason();
        }
        // 不用下载完就能开始播放。
        m_writer.shouldOptimizeForNetworkUse = YES;
        const CGSize size = video.naturalSize;
        QList<Stream> streams
        {
            addStream(
                video,
                @{(id)kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange)},
                mp4VideoSettings(int(size.width), int(size.height),
                                 std::max(1, int(std::lround(video.nominalFrameRate)))))
        };
        if (audio)
            streams.append(addStream(audio, @{AVFormatIDKey : @(kAudioFormatLinearPCM)}, mp4AudioSettings()));

        if ([m_reader startReading] && [m_writer startWriting]) {
            [m_writer startSessionAtSourceTime:kCMTimeZero];
            copy(streams, CMTimeGetSeconds(kept.duration), isCanceled, onProgress);
        }
        if (isCanceled || m_reader.status == AVAssetReaderStatusFailed
            || m_writer.status != AVAssetWriterStatusWriting) {
            m_error = m_reader.error ? m_reader.error : m_writer.error;
            [m_reader cancelReading];
            [m_writer cancelWriting];
            QFile::remove(m_target);
            return isCanceled ? QString() : reason();
        }
        [m_writer endSessionAtSourceTime:kept.duration];
        waitFor([this](dispatch_block_t done) { [m_writer finishWritingWithCompletionHandler:done]; });
        if (m_writer.status == AVAssetWriterStatusCompleted && !isCanceled)
            return {};
        m_error = m_writer.error;
        QFile::remove(m_target);
        return isCanceled ? QString() : reason();
    }

private:
    struct Stream {
        AVAssetReaderTrackOutput *output = nil;
        AVAssetWriterInput *input = nil;
        bool isFinished = false;
    };

    // 把留下的几段接在一起。
    AVAsset *keptParts()
    {
        AVURLAsset *source = openAsset(m_path);
        AVMutableComposition *composition = [AVMutableComposition composition];
        qint64 length = 0;
        for (const TimeRange &part : m_kept) {
            const CMTimeRange range = CMTimeRangeFromTimeToTime(toTime(part.start), toTime(part.end));
            NSError *failure = nil;
            waitFor([&](dispatch_block_t done) {
                NSError *__strong *result = &failure;
                [composition insertTimeRange:range
                                     ofAsset:source
                                      atTime:toTime(length)
                           completionHandler:^(NSError *error) {
                               *result = error;
                               done();
                           }];
            });
            if (failure) {
                m_error = failure;
                break;
            }
            length += part.end - part.start;
        }
        // 竖拍的视频靠这个标记转正，接在一起时系统不会带过来。
        [composition tracksWithMediaType:AVMediaTypeVideo].firstObject.preferredTransform =
            trackOf(source, AVMediaTypeVideo).preferredTransform;
        return composition;
    }

    Stream addStream(AVAssetTrack *track, NSDictionary *decoded, NSDictionary *encoded)
    {
        AVAssetReaderTrackOutput *output = [AVAssetReaderTrackOutput assetReaderTrackOutputWithTrack:track
                                                                                      outputSettings:decoded];
        output.alwaysCopiesSampleData = NO;
        [m_reader addOutput:output];
        AVAssetWriterInput *input = [AVAssetWriterInput assetWriterInputWithMediaType:track.mediaType
                                                                       outputSettings:encoded];
        input.transform = track.preferredTransform;
        [m_writer addInput:input];
        return {output, input};
    }

    // 哪条准备好了就写哪条，一直到都写完。写不进去时系统不再通知，所以自己查，不用它的回调。
    void copy(QList<Stream> &streams, double duration, const std::atomic<bool> &isCanceled,
              const std::function<void(int)> &onProgress)
    {
        const auto isFinished = [](const Stream &stream) { return stream.isFinished; };
        while (!std::ranges::all_of(streams, isFinished)) {
            bool isWaiting = true;
            for (Stream &stream : streams) {
                if (isCanceled || m_writer.status != AVAssetWriterStatusWriting)
                    return;
                if (stream.isFinished || !stream.input.readyForMoreMediaData)
                    continue;
                isWaiting = false;
                @autoreleasepool {
                    CMSampleBufferRef sample = [stream.output copyNextSampleBuffer];
                    if (!sample) {
                        [stream.input markAsFinished];
                        stream.isFinished = true;
                        continue;
                    }
                    [stream.input appendSampleBuffer:sample];
                    if ([stream.output.mediaType isEqualToString:AVMediaTypeVideo])
                        onProgress(
                            int(CMTimeGetSeconds(CMSampleBufferGetPresentationTimeStamp(sample)) / duration * 100));
                    CFRelease(sample);
                }
            }
            if (isWaiting)
                [NSThread sleepForTimeInterval:0.001];
        }
    }

    QString reason() const
    {
        // 文件里没有画面时，系统不报告错误。
        NSError *error = m_error
            ? m_error
            : [NSError errorWithDomain:AVFoundationErrorDomain code:AVErrorNoDataCaptured userInfo:nil];
        return QString::fromNSString(error.localizedDescription);
    }

    QString m_path;
    QString m_target;
    QList<TimeRange> m_kept;
    AVAssetReader *m_reader = nil;
    AVAssetWriter *m_writer = nil;
    NSError *m_error = nil;
};

class BackgroundExport : public VideoExport {
public:
    // block 里引用参数不会复制，所以都按值传入。
    BackgroundExport(QString path, QString target, QList<TimeRange> kept, std::function<void(int)> onProgress,
                     std::function<void(const QString &)> done)
        : m_isCanceled(std::make_shared<std::atomic<bool>>(false))
    {
        const auto isCanceled = m_isCanceled;
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            int shown = 0;
            const QString error = Exporter(path, target, kept).run(*isCanceled, [&](int percent) {
                if (std::exchange(shown, percent) == percent)
                    return;
                const auto stopped = isCanceled;
                const auto report = onProgress;
                dispatch_async(dispatch_get_main_queue(), ^{
                    if (!*stopped)
                        report(percent);
                });
            });
            dispatch_async(dispatch_get_main_queue(), ^{
                if (!*isCanceled)
                    done(error);
                else
                    // 刚写完就取消了。
                    QFile::remove(target);
            });
        });
    }
    ~BackgroundExport() override { *m_isCanceled = true; }

private:
    std::shared_ptr<std::atomic<bool>> m_isCanceled;
};

} // namespace

std::unique_ptr<VideoPlayer> openVideo(const QString &path, QWidget *view, std::function<void(qint64)> onOpened)
{
    NSView *parent = (__bridge NSView *)reinterpret_cast<void *>(view->winId());
    return std::make_unique<SystemPlayer>([[StasisVideoView alloc] initWithPath:path
                                                                         parent:parent
                                                                       onOpened:std::move(onOpened)]);
}

QList<QImage> videoThumbnails(const QString &path, qint64 duration, int count, const QSize &size,
                              const std::atomic<bool> &isCanceled)
{
    AVURLAsset *asset = openAsset(path);
    AVAssetTrack *track = trackOf(asset, AVMediaTypeVideo);
    QList<QImage> images(count);
    if (!track)
        return images;
    AVAssetImageGenerator *generator = [AVAssetImageGenerator assetImageGeneratorWithAsset:asset];
    generator.appliesPreferredTrackTransform = YES;
    const CGRect turned = CGRectApplyAffineTransform({CGPointZero, track.naturalSize}, track.preferredTransform);
    const QSize natural = QSizeF::fromCGSize(turned.size).toSize();
    generator.maximumSize = natural.scaled(size, Qt::KeepAspectRatioByExpanding).toCGSize();
    // 只要在这一段里，差一点看不出来。取关键帧附近的比每次都从头解码快得多。
    generator.requestedTimeToleranceBefore = generator.requestedTimeToleranceAfter = toTime(duration / count / 2);
    NSMutableArray<NSValue *> *times = [NSMutableArray array];
    for (int i = 0; i < count; ++i)
        [times addObject:[NSValue valueWithCMTime:toTime(duration * (2 * i + 1) / (2 * count))]];
    int left = count;
    waitFor([&](dispatch_block_t done) {
        QList<QImage> *result = &images;
        int *remaining = &left;
        const std::atomic<bool> *canceled = &isCanceled;
        [generator generateCGImagesAsynchronouslyForTimes:times
                                        completionHandler:^(CMTime time, CGImageRef image, CMTime,
                                                            AVAssetImageGeneratorResult, NSError *) {
                                            if (image)
                                                (*result)[toMilliseconds(time) * count / duration] = toImage(image);
                                            // 没有取的几张也会各调用一次。
                                            if (*canceled)
                                                [generator cancelAllCGImageGeneration];
                                            if (--*remaining == 0)
                                                done();
                                        }];
    });
    return images;
}

QList<float> soundLevels(const QString &path, int count, const std::atomic<bool> &isCanceled)
{
    AVURLAsset *asset = openAsset(path);
    AVAssetTrack *track = trackOf(asset, AVMediaTypeAudio);
    AVAssetReader *reader = track ? [AVAssetReader assetReaderWithAsset:asset error:nil] : nil;
    if (!reader)
        return {};
    AVAssetReaderTrackOutput *output =
        [AVAssetReaderTrackOutput assetReaderTrackOutputWithTrack:track
                                                   outputSettings:@{
                                                       AVFormatIDKey : @(kAudioFormatLinearPCM),
                                                       AVLinearPCMBitDepthKey : @16,
                                                       AVLinearPCMIsFloatKey : @NO,
                                                       AVLinearPCMIsBigEndianKey : @NO,
                                                       AVLinearPCMIsNonInterleaved : @NO,
                                                   }];
    [reader addOutput:output];
    [reader startReading];
    QList<float> levels(count);
    const double duration = CMTimeGetSeconds(asset.duration);
    while (CMSampleBufferRef sample = isCanceled ? nullptr : [output copyNextSampleBuffer]) {
        const double time = CMTimeGetSeconds(CMSampleBufferGetPresentationTimeStamp(sample));
        CMBlockBufferRef data = CMSampleBufferGetDataBuffer(sample);
        QList<qint16> samples(qsizetype(CMBlockBufferGetDataLength(data) / sizeof(qint16)));
        CMBlockBufferCopyDataBytes(data, 0, size_t(samples.size()) * sizeof(qint16), samples.data());
        const double length = CMTimeGetSeconds(CMSampleBufferGetDuration(sample));
        for (qsizetype i = 0; i < samples.size(); ++i) {
            const double at = time + length * double(i) / double(samples.size());
            float &level = levels[std::clamp(int(at / duration * count), 0, count - 1)];
            level = std::max(level, std::abs(float(samples[i])) / 32768);
        }
        CFRelease(sample);
    }
    return levels;
}

std::unique_ptr<VideoExport> exportVideo(const QString &path, const QString &target, const QList<TimeRange> &kept,
                                         std::function<void(int)> onProgress, std::function<void(const QString &)> done)
{
    return std::make_unique<BackgroundExport>(path, target, kept, std::move(onProgress), std::move(done));
}

} // namespace stasis::platform
