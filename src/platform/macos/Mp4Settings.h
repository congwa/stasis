#pragma once

#import <Foundation/Foundation.h>

namespace stasis::platform {

// 写 MP4 时交给 AVAssetWriterInput 的编码参数。录屏和剪辑用同样的，剪完以后画质和大小才差不多。
NSDictionary *mp4VideoSettings(int width, int height, int framesPerSecond);
NSDictionary *mp4AudioSettings();

} // namespace stasis::platform
