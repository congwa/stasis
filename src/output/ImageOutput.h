#pragma once

#include <QList>
#include <QString>

class QColorSpace;
class QImage;
class QMimeData;

namespace stasis::output {

void copyImage(const QImage &image);

// data 里的图片。里面是文件时，读取其中第一个图片文件。没有图片时为空。
QImage imageIn(const QMimeData &data);
// 剪贴板里的图片，同上。
QImage copiedImage();
// 读取图片文件，按文件里记录的方向转正。读不出来时为空。
QImage readImage(const QString &path);

// 把 image 编码成 PNG 写进 path，返回有没有写成。大图片编码很慢，在后台调用。
bool writePng(const QImage &image, const QString &path);

// 变成和截图一样的图片：32 位像素，用 space 色彩空间。没有写明色彩空间的图片按 sRGB 理解。
QImage toScreenshotPixels(QImage image, const QColorSpace &space);

// 截图可以保存成的格式。
struct ImageFormat {
    // 文件的扩展名，也是保存设置时用的名字。
    QString suffix;
    QString name;
    // 在设置里说明它适合什么，这是 translations/ 里的键。
    const char *detailKey;
    // 图片的宽和高最多多少像素。
    int maxSide;
    // 交给 QImageWriter 的画质。WebP 和 AVIF 不由它写，填 -1。
    int quality;
};

const QList<ImageFormat> &imageFormats();

// 默认保存成哪种格式，用扩展名表示。弹出保存对话框时先选中它，还可以换。
QString defaultImageFormat();
void setDefaultImageFormat(const QString &suffix);

// 保存时要不要直接写进 imageDirectory()，不弹出对话框。
bool savesDirectly();
void setSavesDirectly(bool direct);

// 在截图界面里复制时，要不要也写一份到 imageDirectory()。
bool savesCopies();
void setSavesCopies(bool saves);

// 直接保存到哪个文件夹，默认是系统的“图片”文件夹。
QString imageDirectory();
void setImageDirectory(const QString &directory);

// 保存的图片是什么，决定对话框的标题和文件名。
enum class ImageKind { Screenshot, Collage };

// 保存图片，返回要不要保存。弹出对话框让用户选位置和格式，选的位置不能写入时提示原因，让用户另选，直到选好或者取消。
// savesDirectly() 时不弹出对话框。文件都在后台写，这里不等，没能写入时再提示原因，让用户另选位置。
bool saveImage(const QImage &image, ImageKind kind = ImageKind::Screenshot);

// 同上，本程序不在前台时用。要弹出对话框时先切到前台，之后回到用户原来的程序。
void saveImageFromBackground(const QImage &image);

// 在截图界面里复制了 image。savesCopies() 时在后台保存，没能写入时和上面一样。
void saveCopiedImage(const QImage &image);

// 开始或结束截图。截图界面盖住整个屏幕，后台没能写入的图片等它结束以后再提示。
void setCapturing(bool capturing);

// 后台没能写入，正在提示或者等用户另选位置。这时不能开始截图，截图界面会盖住对话框。
bool isAskingAboutUnsaved();

} // namespace stasis::output
