#pragma once

class QString;

namespace stasis::output {

// 录制时用的文件，suffix 是扩展名。放在系统的临时文件夹里，系统会清理很久没用的文件。
QString newRecordingPath(const QString &suffix);

// 复制 path 这个文件，可以粘贴到聊天软件或访达里。
void copyFile(const QString &path);

// 录好以后保存到哪个文件夹，默认是系统的“影片”文件夹。
QString recordingDirectory();
void setRecordingDirectory(const QString &directory);

// 录屏存好以后要不要打开所在的文件夹，默认打开。
bool opensRecordingFolder();
void setOpensRecordingFolder(bool on);
// 打开存好的 path 所在的文件夹，选中它。用户关掉了就什么也不做。
void revealRecording(const QString &path);

// 把录好的 path 移到 recordingDirectory()，返回新的位置。没能写入时提示原因，让用户另选位置，
// 用户取消时返回空。
QString saveRecording(const QString &path);

// 最近一次保存的、能剪辑的录屏，没有或者已经删掉时为空。
QString lastRecording();

// 用剪好的 trimmed 换掉录屏 path，原来的移到废纸篓，返回剪好的在哪里。没有废纸篓时原来的不动，剪好的放在旁边，
// 名字后面加上“剪辑”。没能写入时返回空，path 不变。
QString replaceRecording(const QString &path, const QString &trimmed);

} // namespace stasis::output
