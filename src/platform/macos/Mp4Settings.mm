#include "platform/macos/Mp4Settings.h"

#include "platform/ScreenRecording.h"
#include "platform/SoundMixer.h"

#import <AVFoundation/AVFoundation.h>
#import <VideoToolbox/VideoToolbox.h>

namespace stasis::platform {

namespace {

// 画质从 0 到 1，再高时文件大很多，看不出更清楚。
constexpr double kVideoQuality = 0.6;
constexpr int kAacBitRate = 128000;

} // namespace

NSDictionary *mp4VideoSettings(int width, int height, int framesPerSecond)
{
    return @{
        AVVideoCodecKey : AVVideoCodecTypeH264,
        AVVideoWidthKey : @(width),
        AVVideoHeightKey : @(height),
        // 和截到的画面一致，系统就不会再转换颜色。
        AVVideoColorPropertiesKey : @{
            AVVideoColorPrimariesKey : AVVideoColorPrimaries_ITU_R_709_2,
            AVVideoTransferFunctionKey : AVVideoTransferFunction_IEC_sRGB,
            AVVideoYCbCrMatrixKey : AVVideoYCbCrMatrix_ITU_R_709_2,
        },
        AVVideoCompressionPropertiesKey : @{
            (id)kVTCompressionPropertyKey_Quality : @(kVideoQuality),
            AVVideoProfileLevelKey : AVVideoProfileLevelH264HighAutoLevel,
            AVVideoH264EntropyModeKey : AVVideoH264EntropyModeCABAC,
            AVVideoMaxKeyFrameIntervalDurationKey : @(kKeyFrameSeconds),
            AVVideoExpectedSourceFrameRateKey : @(framesPerSecond),
            AVVideoAllowFrameReorderingKey : @NO,
        },
    };
}

NSDictionary *mp4AudioSettings()
{
    return @{
        AVFormatIDKey : @(kAudioFormatMPEG4AAC),
        AVSampleRateKey : @(SoundMixer::kSampleRate),
        AVNumberOfChannelsKey : @2,
        AVEncoderBitRateKey : @(kAacBitRate),
    };
}

} // namespace stasis::platform
