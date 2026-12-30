#include "platform/VideoEditing.h"

#include "platform/ScreenRecording.h"
#include "platform/SoundMixer.h"
#include "platform/Translation.h"
#include "platform/windows/Mp4Writer.h"
#include "platform/windows/WinRtError.h"
#include "platform/windows/WorkerCom.h"

#include <QColorSpace>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QPalette>
#include <QWidget>

#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfplay.h>
#include <mfreadwrite.h>
#include <propvarutil.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

namespace stasis::platform {

namespace {

// 系统的时间单位是 100 纳秒。
constexpr qint64 kMillisecond = 10'000;
constexpr qint64 kSecond = 1000 * kMillisecond;
constexpr qint64 kKeyFrameInterval = kKeyFrameSeconds * kSecond;
constexpr DWORD kVideo = DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
constexpr DWORD kAudio = DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM);
constexpr UINT32 kChannels = 2;

const wchar_t *toWide(const QString &text)
{
    return reinterpret_cast<const wchar_t *>(text.utf16());
}

// 从 MP4 里读出画面和声音。出错时抛出 winrt::hresult_error。
class VideoReader {
public:
    // graphics 不为空时由显卡解码和转换，适合跳着看画面。保存时每一帧都要取回内存，用它不会更快。
    explicit VideoReader(const QString &path, const winrt::com_ptr<IMFDXGIDeviceManager> &graphics = nullptr)
    {
        winrt::check_hresult(MFStartup(MF_VERSION));
        winrt::com_ptr<IMFAttributes> attributes;
        winrt::check_hresult(MFCreateAttributes(attributes.put(), 3));
        // 让系统把画面转换成 RGB。
        winrt::check_hresult(attributes->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE));
        if (graphics) {
            winrt::check_hresult(attributes->SetUnknown(MF_SOURCE_READER_D3D_MANAGER, graphics.get()));
            winrt::check_hresult(attributes->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE));
        }
        winrt::check_hresult(
            MFCreateSourceReaderFromURL(toWide(QDir::toNativeSeparators(path)), attributes.get(), m_reader.put()));
        winrt::check_hresult(m_reader->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS), FALSE));
    }

    void readVideo()
    {
        winrt::com_ptr<IMFMediaType> type;
        winrt::check_hresult(MFCreateMediaType(type.put()));
        winrt::check_hresult(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video));
        winrt::check_hresult(type->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32));
        winrt::check_hresult(m_reader->SetCurrentMediaType(kVideo, nullptr, type.get()));
        winrt::check_hresult(m_reader->SetStreamSelection(kVideo, TRUE));

        winrt::com_ptr<IMFMediaType> current;
        winrt::check_hresult(m_reader->GetCurrentMediaType(kVideo, current.put()));
        UINT32 width = 0;
        UINT32 height = 0;
        winrt::check_hresult(MFGetAttributeSize(current.get(), MF_MT_FRAME_SIZE, &width, &height));
        m_size = QSize(int(width), int(height));
        UINT32 frames = 0;
        UINT32 seconds = 0;
        if (SUCCEEDED(MFGetAttributeRatio(current.get(), MF_MT_FRAME_RATE, &frames, &seconds)) && seconds > 0)
            m_framesPerSecond = std::max(1, int(std::lround(double(frames) / seconds)));
        // 负数表示从最下面一行开始放。
        UINT32 stride = 0;
        m_stride = SUCCEEDED(current->GetUINT32(MF_MT_DEFAULT_STRIDE, &stride)) ? LONG(stride) : LONG(width * 4);
    }

    // 没有声音时返回 false。
    bool readAudio()
    {
        winrt::com_ptr<IMFMediaType> type;
        winrt::check_hresult(MFCreateMediaType(type.put()));
        winrt::check_hresult(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio));
        winrt::check_hresult(type->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_Float));
        winrt::check_hresult(type->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, SoundMixer::kSampleRate));
        winrt::check_hresult(type->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, kChannels));
        const HRESULT result = m_reader->SetCurrentMediaType(kAudio, nullptr, type.get());
        if (result == MF_E_INVALIDSTREAMNUMBER)
            return false;
        winrt::check_hresult(result);
        winrt::check_hresult(m_reader->SetStreamSelection(kAudio, TRUE));
        return true;
    }

    QSize size() const { return m_size; }
    int framesPerSecond() const { return m_framesPerSecond; }

    qint64 duration() const
    {
        PROPVARIANT value;
        winrt::check_hresult(
            m_reader->GetPresentationAttribute(DWORD(MF_SOURCE_READER_MEDIASOURCE), MF_PD_DURATION, &value));
        return qint64(value.uhVal.QuadPart);
    }

    // 接下来从 time 以前最近的关键帧开始读。
    void seek(qint64 time)
    {
        PROPVARIANT value;
        winrt::check_hresult(InitPropVariantFromInt64(time, &value));
        winrt::check_hresult(m_reader->SetCurrentPosition(GUID_NULL, value));
    }

    struct Sample {
        qint64 time = 0;
        winrt::com_ptr<IMFMediaBuffer> buffer;
    };

    // stream 里的下一份数据，读完了返回空。
    std::optional<Sample> next(DWORD stream)
    {
        while (true) {
            DWORD flags = 0;
            LONGLONG time = 0;
            winrt::com_ptr<IMFSample> sample;
            winrt::check_hresult(m_reader->ReadSample(stream, 0, nullptr, &flags, &time, sample.put()));
            if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
                return std::nullopt;
            if (!sample)
                continue;
            Sample result{time, nullptr};
            winrt::check_hresult(sample->ConvertToContiguousBuffer(result.buffer.put()));
            return result;
        }
    }

    // 把画面复制到 target，大小和 size() 一样。
    void copyFrame(const Sample &sample, QImage &target) const
    {
        BYTE *data = nullptr;
        winrt::check_hresult(sample.buffer->Lock(&data, nullptr, nullptr));
        const BYTE *first = m_stride < 0 ? data + qsizetype(-m_stride) * (m_size.height() - 1) : data;
        for (int y = 0; y < m_size.height(); ++y)
            std::memcpy(target.scanLine(y), first + qsizetype(m_stride) * y, size_t(m_size.width()) * 4);
        winrt::check_hresult(sample.buffer->Unlock());
    }

    static std::vector<float> soundOf(const Sample &sample)
    {
        BYTE *data = nullptr;
        DWORD byteCount = 0;
        winrt::check_hresult(sample.buffer->Lock(&data, nullptr, &byteCount));
        std::vector<float> samples(byteCount / sizeof(float));
        std::memcpy(samples.data(), data, samples.size() * sizeof(float));
        winrt::check_hresult(sample.buffer->Unlock());
        return samples;
    }

private:
    winrt::com_ptr<IMFSourceReader> m_reader;
    QSize m_size;
    int m_framesPerSecond = 30;
    LONG m_stride = 0;
};

// 系统自带的播放器，直接画在 view 的窗口里。它的通知都在主线程里收到。
class SystemPlayer : public VideoPlayer {
public:
    SystemPlayer(const QString &path, QWidget *view, std::function<void(qint64)> onOpened)
        : m_events(winrt::make_self<Events>(this))
        , m_onOpened(std::move(onOpened))
    {
        const auto window = reinterpret_cast<HWND>(view->winId());
        HRESULT result = MFPCreateMediaPlayer(nullptr, FALSE, 0, m_events.get(), window, m_player.put());
        if (SUCCEEDED(result)) {
            const QColor color = view->palette().color(QPalette::Window);
            m_player->SetBorderColor(RGB(color.red(), color.green(), color.blue()));
            result = m_player->CreateMediaItemFromURL(toWide(QDir::toNativeSeparators(path)), FALSE, 0, nullptr);
        }
        // 和打开成功时一样，过一会儿才通知。
        if (FAILED(result))
            QMetaObject::invokeMethod(qApp, [events = m_events] { events->report(0); }, Qt::QueuedConnection);
    }
    ~SystemPlayer() override
    {
        m_events->player = nullptr;
        if (m_player)
            m_player->Shutdown();
    }

    void setPlaying(bool playing) override
    {
        if (!m_player)
            return;
        if (playing)
            m_player->Play();
        else
            m_player->Pause();
    }

    void seek(qint64 time) override
    {
        // 每次都打断上一次时，拖动中一直等不到画面，所以跳完再跳。
        if (m_target) {
            m_next = time;
            return;
        }
        PROPVARIANT value;
        if (m_player && SUCCEEDED(InitPropVariantFromInt64(time * kMillisecond, &value))
            && SUCCEEDED(m_player->SetPosition(MFP_POSITIONTYPE_100NS, &value)))
            m_target = time;
    }

    qint64 position() const override
    {
        if (m_next)
            return *m_next;
        if (m_target)
            return *m_target;
        PROPVARIANT value;
        if (!m_player || FAILED(m_player->GetPosition(MFP_POSITIONTYPE_100NS, &value)))
            return 0;
        return qint64(value.uhVal.QuadPart) / kMillisecond;
    }

private:
    struct Events : winrt::implements<Events, IMFPMediaPlayerCallback> {
        explicit Events(SystemPlayer *player)
            : player(player)
        {
        }

        void STDMETHODCALLTYPE OnMediaPlayerEvent(MFP_EVENT_HEADER *event) override
        {
            if (player)
                player->handle(event);
        }

        void report(qint64 duration)
        {
            if (player && player->m_onOpened)
                std::exchange(player->m_onOpened, nullptr)(duration);
        }

        SystemPlayer *player;
    };

    void handle(MFP_EVENT_HEADER *event)
    {
        if (FAILED(event->hrEvent)) {
            m_events->report(0);
            finishSeeking();
            return;
        }
        switch (event->eEventType) {
        case MFP_EVENT_TYPE_MEDIAITEM_CREATED:
            m_player->SetMediaItem(MFP_GET_MEDIAITEM_CREATED_EVENT(event)->pMediaItem);
            break;
        case MFP_EVENT_TYPE_MEDIAITEM_SET: {
            // 停着时也显示第一帧。
            m_player->Pause();
            PROPVARIANT value;
            const bool isKnown = SUCCEEDED(m_player->GetDuration(MFP_POSITIONTYPE_100NS, &value));
            m_events->report(isKnown ? qint64(value.uhVal.QuadPart) / kMillisecond : 0);
            break;
        }
        case MFP_EVENT_TYPE_POSITION_SET:
            finishSeeking();
            break;
        default:
            break;
        }
    }

    void finishSeeking()
    {
        m_target.reset();
        if (const auto next = std::exchange(m_next, std::nullopt))
            seek(*next);
    }

    winrt::com_ptr<Events> m_events;
    std::function<void(qint64)> m_onOpened;
    winrt::com_ptr<IMFPMediaPlayer> m_player;
    // 正在跳到哪里，没有在跳时为空。
    std::optional<qint64> m_target;
    // 跳到以后，还要再跳到哪里。
    std::optional<qint64> m_next;
};

// 导出的过程，都在同一个后台线程里。出错时抛出 winrt::hresult_error。
void copyParts(const QString &path, const QString &target, const QList<TimeRange> &kept,
               const std::atomic<bool> &isCanceled, const std::function<void(int)> &onProgress)
{
    // 画面和声音各读一遍，不用管它们在文件里怎样交错。
    VideoReader video(path);
    video.readVideo();
    VideoReader audio(path);
    const bool hasSound = audio.readAudio();
    Mp4Writer writer(target, video.size(), video.framesPerSecond(), hasSound);

    qint64 total = 0;
    for (const TimeRange &part : kept)
        total += (part.end - part.start) * kMillisecond;
    // 已经写好的几段有多长。
    qint64 written = 0;
    for (const TimeRange &part : kept) {
        const qint64 start = part.start * kMillisecond;
        const qint64 end = part.end * kMillisecond;
        // 从关键帧读起，start 以前的只解码，不写。
        video.seek(start);
        if (hasSound)
            audio.seek(start);
        std::optional<VideoReader::Sample> sound = hasSound ? audio.next(kAudio) : std::nullopt;
        const auto writeSound = [&](qint64 until) {
            for (; sound && sound->time < until; sound = audio.next(kAudio)) {
                std::vector<float> samples = VideoReader::soundOf(*sound);
                // 去掉这一段以外的部分。
                const auto indexOf = [&](qint64 time) {
                    const qint64 index = (time - sound->time) * SoundMixer::kSampleRate / kSecond * kChannels;
                    return std::clamp<qint64>(index, 0, qint64(samples.size()));
                };
                const qint64 from = indexOf(start);
                samples.erase(samples.begin() + indexOf(end), samples.end());
                samples.erase(samples.begin(), samples.begin() + std::min<qint64>(from, qint64(samples.size())));
                if (!samples.empty())
                    writer.addSound(samples, written + std::max(sound->time, start) - start);
            }
        };
        while (const auto frame = video.next(kVideo)) {
            if (isCanceled)
                return;
            if (frame->time >= end)
                break;
            if (frame->time < start)
                continue;
            const qint64 time = written + frame->time - start;
            QImage image = writer.newFrame();
            video.copyFrame(*frame, image);
            writer.addFrame(time);
            writeSound(frame->time);
            onProgress(int(time * 100 / total));
        }
        writeSound(end);
        written += end - start;
    }
    writer.finish();
}

class BackgroundExport : public VideoExport {
public:
    BackgroundExport(const QString &path, const QString &target, const QList<TimeRange> &kept,
                     std::function<void(int)> onProgress, std::function<void(const QString &)> done)
        : m_isCanceled(std::make_shared<std::atomic<bool>>(false))
        , m_thread([=, isCanceled = m_isCanceled] {
            prepareWorkerCom();
            const auto report = [isCanceled](std::function<void()> callback) {
                QMetaObject::invokeMethod(qApp, [isCanceled, callback = std::move(callback)] {
                    if (!*isCanceled)
                        callback();
                });
            };
            QString error;
            try {
                int shown = 0;
                copyParts(path, target, kept, *isCanceled, [&](int percent) {
                    if (std::exchange(shown, percent) != percent)
                        report([onProgress, percent] { onProgress(percent); });
                });
            } catch (const winrt::hresult_error &failure) {
                error = reasonOf(failure);
                if (error.isEmpty())
                    error = tr("recording.failed.write");
            }
            if (*isCanceled || !error.isEmpty())
                QFile::remove(target);
            report([done, error] { done(error); });
        })
    {
    }
    ~BackgroundExport() override
    {
        *m_isCanceled = true;
        // 每写一帧检查一次，很快就会结束。
        m_thread.join();
    }

private:
    std::shared_ptr<std::atomic<bool>> m_isCanceled;
    std::thread m_thread;
};

} // namespace

std::unique_ptr<VideoPlayer> openVideo(const QString &path, QWidget *view, std::function<void(qint64)> onOpened)
{
    return std::make_unique<SystemPlayer>(path, view, std::move(onOpened));
}

QList<QImage> videoThumbnails(const QString &path, qint64 duration, int count, const QSize &size,
                              const std::atomic<bool> &isCanceled)
{
    prepareWorkerCom();
    QList<QImage> images(count);
    try {
        VideoReader reader(path, createGraphicsManager());
        reader.readVideo();
        const QSize scaled = reader.size().scaled(size, Qt::KeepAspectRatioByExpanding);
        const qint64 part = duration * kMillisecond / count;
        std::optional<VideoReader::Sample> frame;
        for (int i = 0; i < count; ++i) {
            // 跳转以后要从前一个关键帧开始解码。上一张已经过了那里时接着往后读，不用从头再解码一遍。
            const qint64 middle = part * i + part / 2;
            if (!frame || frame->time < middle / kKeyFrameInterval * kKeyFrameInterval) {
                reader.seek(middle);
                frame = reader.next(kVideo);
            }
            // 读到的可能还在这一段的前面，接着读到这一段里为止。
            while (frame && frame->time < part * i && !isCanceled)
                frame = reader.next(kVideo);
            if (!frame || isCanceled)
                break;
            QImage image(reader.size(), QImage::Format_RGB32);
            reader.copyFrame(*frame, image);
            images[i] = image.scaled(scaled, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            images[i].setColorSpace(QColorSpace::SRgb);
        }
    } catch (const winrt::hresult_error &) {
        // 没有缩略图也能剪。
    }
    return images;
}

QList<float> soundLevels(const QString &path, int count, const std::atomic<bool> &isCanceled)
{
    prepareWorkerCom();
    try {
        VideoReader reader(path);
        if (!reader.readAudio())
            return {};
        QList<float> levels(count);
        const double duration = double(reader.duration());
        while (const auto sound = isCanceled ? std::nullopt : reader.next(kAudio)) {
            const std::vector<float> samples = VideoReader::soundOf(*sound);
            for (size_t i = 0; i < samples.size(); ++i) {
                const double time = double(sound->time) + double(i / kChannels) * kSecond / SoundMixer::kSampleRate;
                float &level = levels[std::clamp(int(time / duration * count), 0, count - 1)];
                level = std::max(level, std::min(std::abs(samples[i]), 1.0F));
            }
        }
        return levels;
    } catch (const winrt::hresult_error &) {
        return {};
    }
}

std::unique_ptr<VideoExport> exportVideo(const QString &path, const QString &target, const QList<TimeRange> &kept,
                                         std::function<void(int)> onProgress, std::function<void(const QString &)> done)
{
    return std::make_unique<BackgroundExport>(path, target, kept, std::move(onProgress), std::move(done));
}

} // namespace stasis::platform
