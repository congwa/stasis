#include "support/Fixture.h"

#include "collage/Canvas.h"

#include <QApplication>
#include <QClipboard>
#include <QLabel>
#include <QMessageBox>
#include <QMimeData>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSettings>

#include <qpa/qplatformdrag.h>

// 拼图窗口：打开、添加图片、撤销、导出和关闭。
class CollageTest : public Fixture {
    Q_OBJECT

private slots:
    void pinsStartCollage();
    void emptyCollageHasNothingToExport();
    void minimizedCollageComesBack();
    void imagesArePasted();
    void filesArePasted();
    void onlyImagesArePasted();
    void imagesAreDropped();
    void otherContentIsNotAccepted();
    void filesAreChosen();
    void unreadableFilesAreNamed();
    void changesAreUndone();
    void collageIsCopied();
    void collageIsSaved();
    void collageIsSavedDirectly();
    void savingCollageMayFail();
#ifdef Q_OS_MACOS
    void longCollageCanBeSavedAsAvif();
#endif
    void longCollageIsComplete();
    void zoomFollowsCanvas();
    void slightMovementDoesNotScroll();
    void closingAsksToSave_data();
    void closingAsksToSave();
    void savedCollageClosesDirectly();
    void closingTwiceAsksOnce();
    void windowIsReadable();

private:
    QString labelText(const QString &name) const { return collage::collageWindow()->findChild<QLabel *>(name)->text(); }
    // 像系统那样把 data 拖到 widget 上，返回能不能接收。
    bool dragOver(const QMimeData &data, const QWidget *widget) const;
    void dragAway() const;
    void drop(const QMimeData &data, const QWidget *widget) const;
    // 拖进来时盖住窗口的遮罩。
    bool showsDropHint() const { return collage::collageWindow()->findChild<QWidget *>("dropHint")->isVisible(); }
    // 在新的文件夹里保存 images，文件名是 1.png、2.png……
    QList<QUrl> savedFiles(const QList<QImage> &images);
    // 打开保存对话框以后，保存到 m_files 里，文件的位置写进 path。
    std::function<void(QDialog *)> saveInto(QString *path, QString *title = nullptr) const;

    QTemporaryDir m_files;
};

namespace {

const QList<QImage> kPictures{collagePicture({300, 200}, 0), collagePicture({300, 120}, 1),
                              collagePicture({300, 160}, 2)};

const QColor kRed = QColor::fromRgb(200, 40, 40);

void paste(QMimeData *data)
{
    QGuiApplication::clipboard()->setMimeData(data);
}

QMimeData *filesData(const QList<QUrl> &urls)
{
    auto *data = new QMimeData;
    data->setUrls(urls);
    return data;
}

} // namespace

bool CollageTest::dragOver(const QMimeData &data, const QWidget *widget) const
{
    const QPoint pos = widget->mapTo(collage::collageWindow(), widget->rect().center());
    return QWindowSystemInterface::handleDrag(collage::collageWindow()->windowHandle(), &data, pos, Qt::CopyAction,
                                              Qt::LeftButton, {})
        .isAccepted();
}

void CollageTest::dragAway() const
{
    QWindowSystemInterface::handleDrag(collage::collageWindow()->windowHandle(), nullptr, {}, Qt::IgnoreAction, {}, {});
}

void CollageTest::drop(const QMimeData &data, const QWidget *widget) const
{
    QVERIFY(dragOver(data, widget));
    const QPoint pos = widget->mapTo(collage::collageWindow(), widget->rect().center());
    QWindowSystemInterface::handleDrop(collage::collageWindow()->windowHandle(), &data, pos, Qt::CopyAction, {}, {});
}

QList<QUrl> CollageTest::savedFiles(const QList<QImage> &images)
{
    QList<QUrl> urls;
    for (const QImage &image : images) {
        const QString path = m_files.filePath(QString("%1.png").arg(urls.size() + 1));
        image.save(path);
        urls.append(QUrl::fromLocalFile(path));
    }
    return urls;
}

std::function<void(QDialog *)> CollageTest::saveInto(QString *path, QString *title) const
{
    return [this, path, title](QDialog *dialog) {
        auto *files = qobject_cast<QFileDialog *>(dialog);
        if (title)
            *title = files->windowTitle();
        // 每个用例存在单独的文件夹里，同一秒里保存的不会重名。
        const QString directory = m_files.filePath(QTest::currentTestFunction());
        QDir().mkpath(directory);
        files->setDirectory(directory);
        *path = QDir(directory).filePath(fileName(files));
        QMetaObject::invokeMethod(files, "accept");
    };
}

// 从贴图右键进入时，画好的标注也在拼图里。窗口开着时，再加入的排在后面。
void CollageTest::pinsStartCollage()
{
    PinnedImage *first = pinSelection(gradientFrame());
    annotatePin(first);
    openShape(Tool::Rectangle, kFilled);
    draw(toolSpec(Tool::Rectangle), {200, 200}, {300, 260});
    clickButton(toolbar(), "完成标注");
    PinnedImage *second = pinSelection(plainFrame(), {50, 60, 400, 100});

    choosePinMenu(first, "加入拼图");
    collage::CollageWindow *window = collage::collageWindow();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QCOMPARE(window->windowTitle(), "图片拼接");
    const QImage annotated = copiedPin(first);
    QVERIFY(annotated != partOf(gradientFrame().image, kSelection));
    QCOMPARE(difference(copiedCollage(), annotated), "");

    choosePinMenu(second, "加入拼图");
    QCOMPARE(collage::collageWindow(), window);
    QCOMPARE(difference(copiedCollage(), stackedPictures({annotated, copiedPin(second)})), "");
}

// 从菜单打开时是空的，没有东西可以复制和保存。
void CollageTest::emptyCollageHasNothingToExport()
{
    openCollage();
    QVERIFY(!collageButton("复制图片")->isEnabled());
    QVERIFY(!collageButton("保存图片…")->isEnabled());
    QVERIFY(copiedCollage().isNull());
    QCOMPARE(labelText("size"), "");
    QVERIFY(!collage::collageWindow()->findChild<QWidget *>("suggestion")->isVisible());

    // 没有图片时直接关闭，回到用户上一个使用的程序。
    frontLeft = false;
    pressInCollage(QKeySequence::Close);
    QVERIFY(frontLeft);
    QTRY_VERIFY(!collage::collageWindow());
    QVERIFY(collage::closeCollage());
}

void CollageTest::minimizedCollageComesBack()
{
    openCollage({kPictures[0]});
    collage::collageWindow()->setWindowState(Qt::WindowMinimized);
    QVERIFY(collage::collageWindow()->isMinimized());
    collage::showCollage();
    QVERIFY(!collage::collageWindow()->isMinimized());
    QCOMPARE(difference(copiedCollage(), kPictures[0]), "");
}

void CollageTest::imagesArePasted()
{
    openCollage({kPictures[0]});
    QGuiApplication::clipboard()->setImage(kPictures[1]);
    pressInCollage(QKeySequence::Paste);
    QCOMPARE(difference(copiedCollage(), stackedPictures({kPictures[0], kPictures[1]})), "");
    QCOMPARE(labelText("size"), "300 × 320 px");

    // 没有写明色彩空间的颜色按 sRGB 理解，2 倍屏的截图按像素拼。
    QImage plain(300, 40, QImage::Format_ARGB32);
    plain.fill(QColor::fromRgb(0, 180, 42));
    plain.setDevicePixelRatio(2);
    QGuiApplication::clipboard()->setImage(plain);
    pressInCollage(QKeySequence::Paste);
    const QImage collage = copiedCollage();
    QCOMPARE(collage.size(), QSize(300, 360));
    QVERIFY(sameColor(mainColor(collage, {{150, 340}}), QColor::fromRgb(0, 180, 42)));

    pressInCollage(QKeySequence::Undo);
    QCOMPARE(copiedCollage().size(), QSize(300, 320));
}

// 粘贴几个文件时按顺序全部加进来，一次撤销全部去掉。
void CollageTest::filesArePasted()
{
    openCollage();
    paste(filesData(savedFiles(kPictures)));
    pressInCollage(QKeySequence::Paste);
    QCOMPARE(difference(copiedCollage(), stackedPictures(kPictures)), "");
    pressInCollage(QKeySequence::Undo);
    QVERIFY(copiedCollage().isNull());

    paste(filesData(savedFiles({kPictures[1]})));
    pressInCollage(QKeySequence::Paste);
    QCOMPARE(difference(copiedCollage(), kPictures[1]), "");
}

void CollageTest::onlyImagesArePasted()
{
    openCollage({kPictures[0]});
    QGuiApplication::clipboard()->setText("一段文字");
    pressInCollage(QKeySequence::Paste);
    QGuiApplication::clipboard()->clear();
    pressInCollage(QKeySequence::Paste);
    QCOMPARE(difference(copiedCollage(), kPictures[0]), "");
}

// 图片可以拖到窗口的任何位置。能接收时盖上遮罩，拖出去或者松手以后消失。
void CollageTest::imagesAreDropped()
{
    openCollage({kPictures[0]});
    const QImage before = collage::collageWindow()->grab().toImage();
    const std::unique_ptr<QMimeData> files(filesData(savedFiles({kPictures[1], kPictures[2]})));
    const QWidget *field = collageField("spacing");
    QVERIFY(dragOver(*files, field));
    QVERIFY(showsDropHint());
    const QImage hinted = collage::collageWindow()->grab().toImage();
    // 整个窗口都盖住了，只有原来就是蓝色的地方看不出来。
    QVERIFY(changedPixels(before, hinted).size() > qsizetype(before.width()) * before.height() * 99 / 100);
    const auto isBlue = [](const QColor &color) { return color.blue() > color.red() && color.blue() > 150; };
    QVERIFY(isBlue(hinted.pixelColor(2, 2)));
    QVERIFY(isBlue(hinted.pixelColor(hinted.width() - 3, hinted.height() - 3)));
    dragAway();
    QVERIFY(!showsDropHint());
    QCOMPARE(collage::collageWindow()->grab().toImage(), before);

    drop(*files, field);
    QVERIFY(!showsDropHint());
    QCOMPARE(difference(copiedCollage(), stackedPictures(kPictures)), "");

    // 从网页里拖出来的图片。
    QMimeData image;
    image.setImageData(kPictures[1]);
    drop(image, collageList());
    QCOMPARE(difference(copiedCollage(), stackedPictures(kPictures + QList{kPictures[1]})), "");
}

void CollageTest::otherContentIsNotAccepted()
{
    openCollage();
    QMimeData text;
    text.setText("一段文字");
    QVERIFY(!dragOver(text, collageList()));
    QVERIFY(!showsDropHint());
    const std::unique_ptr<QMimeData> link(filesData({QUrl("https://example.com/page")}));
    QVERIFY(!dragOver(*link, collageList()));
    QVERIFY(!showsDropHint());
}

// 文件选择框里只能选图片，可以选几张。下次从同一个文件夹开始。
void CollageTest::filesAreChosen()
{
    QSettings().remove("collage/lastDirectory");
    openCollage({kPictures[0]});
    const QList<QUrl> urls = savedFiles({kPictures[1], kPictures[2]});
    QString title;
    QStringList filters;
    QString directory;
    answerDialogs({[&](QDialog *dialog) {
                       auto *files = qobject_cast<QFileDialog *>(dialog);
                       title = files->windowTitle();
                       filters = files->nameFilters();
                       files->setDirectory(m_files.path());
                       files->findChild<QLineEdit *>("fileNameEdit")->setText("\"1.png\" \"2.png\"");
                       QMetaObject::invokeMethod(files, "accept");
                   },
                   [&](QDialog *dialog) {
                       directory = qobject_cast<QFileDialog *>(dialog)->directory().canonicalPath();
                       dialog->reject();
                   }});
    clickInCollage("添加图片…");
    QCOMPARE(title, "添加图片");
    QCOMPARE(filters.size(), 1);
    QVERIFY(filters.first().contains("*.png") && filters.first().contains("*.jpg"));
    const QImage expected = stackedPictures(kPictures);
    QCOMPARE(difference(copiedCollage(), expected), "");

    clickInCollage("添加图片…");
    QCOMPARE(directory, QFileInfo(m_files.path()).canonicalFilePath());
    QCOMPARE(difference(copiedCollage(), expected), "");
}

// 打不开的文件写出名字，其他的照常加进来。
void CollageTest::unreadableFilesAreNamed()
{
    QList<QUrl> urls = savedFiles({kPictures[0], kPictures[1], kPictures[2]});
    for (const int broken : {0, 2}) {
        QFile file(urls[broken].toLocalFile());
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("不是图片");
    }
    openCollage();
    QString shown;
    answerDialogs({answerMessage("好", &shown)});
    const std::unique_ptr<QMimeData> files(filesData(urls));
    drop(*files, collageList());
    // 拖放已经结束，再提示。
    QCOMPARE(shown, "");
    QTRY_COMPARE(shown, "有 2 个文件打不开\n1.png、3.png 不是图片，或者已经损坏。");
    QCOMPARE(difference(copiedCollage(), kPictures[1]), "");

    answerDialogs({answerMessage("好", &shown)});
    paste(filesData({urls[0]}));
    pressInCollage(QKeySequence::Paste);
    QTRY_COMPARE(shown, "有 1 个文件打不开\n1.png 不是图片，或者已经损坏。");
}

void CollageTest::changesAreUndone()
{
    openCollage({kPictures[0]});
    collage::showCollage({kPictures[1]});
    auto *undo = buttonIn(collage::collageWindow(), "撤销");
    auto *redo = buttonIn(collage::collageWindow(), "重做");
    QCOMPARE(undo->toolTip(), nativeKeys("撤销\tCmd+Z"));
    QVERIFY(undo->isEnabled() && !redo->isEnabled());
    clickButton(collage::collageWindow(), "撤销");
    QCOMPARE(difference(copiedCollage(), kPictures[0]), "");
    clickButton(collage::collageWindow(), "撤销");
    QVERIFY(copiedCollage().isNull());
    QVERIFY(!undo->isEnabled());
    clickButton(collage::collageWindow(), "重做");
    pressInCollage(QKeySequence::Redo);
    QVERIFY(!redo->isEnabled());
    QCOMPARE(difference(copiedCollage(), stackedPictures({kPictures[0], kPictures[1]})), "");
}

// 按钮上短暂显示“已复制”。
void CollageTest::collageIsCopied()
{
    openCollage({kPictures[0]});
    QGuiApplication::clipboard()->clear();
    clickInCollage("复制图片");
    QCOMPARE(difference(QGuiApplication::clipboard()->image(), kPictures[0]), "");
    QVERIFY(collageButton("已复制"));
    // 这时切换窗口，文字也不变回去。
    QEvent activated(QEvent::WindowActivate);
    QApplication::sendEvent(collage::collageWindow(), &activated);
    QVERIFY(collageButton("已复制"));
    QTRY_VERIFY(collageButton("复制图片"));
}

void CollageTest::collageIsSaved()
{
    openCollage(kPictures);
    answerDialogs({[](QDialog *dialog) { dialog->reject(); }});
    clickInCollage("保存图片…");
    QVERIFY(collageButton("保存图片…"));

    QString path;
    QString title;
    answerDialogs({saveInto(&path, &title)});
    pressInCollage(QKeySequence::Save);
    QCOMPARE(title, "保存拼图");
    const QRegularExpression name("^拼图 \\d{4}-\\d\\d-\\d\\d \\d\\d\\.\\d\\d\\.\\d\\d\\.png$");
    QVERIFY2(name.match(QFileInfo(path).fileName()).hasMatch(), qPrintable(path));
    QThreadPool::globalInstance()->waitForDone();
    QCOMPARE(difference(QImage(path), stackedPictures(kPictures)), "");
    QVERIFY(collageButton("已保存"));
    QTRY_VERIFY(collageButton("保存图片…"));
}

// 设置里选了直接保存时，按钮上没有省略号，不弹出对话框。
void CollageTest::collageIsSavedDirectly()
{
    openCollage({kPictures[0]});
    QSettings().setValue("output/savesDirectly", true);
    openSettings();
    collage::collageWindow()->activateWindow();
    QTRY_VERIFY(collageButton("保存图片"));
    clickInCollage("保存图片");
    QVERIFY(collageButton("已保存"));
    QThreadPool::globalInstance()->waitForDone();
    const QStringList names = QDir(m_imageDir).entryList(QDir::Files);
    QCOMPARE(names.size(), 1);
    QVERIFY(names.first().startsWith("拼图 "));
    QCOMPARE(difference(QImage(QDir(m_imageDir).filePath(names.first())), kPictures[0]), "");
    QSettings().remove("output/savesDirectly");
}

// 写不进选的文件夹时说明原因，再选别的文件夹。
void CollageTest::savingCollageMayFail()
{
    const QTemporaryDir locked;
    setWritable(locked.path(), false);
    openCollage({kPictures[0]});
    QString warning;
    answerDialogs({[&locked](QDialog *dialog) {
                       qobject_cast<QFileDialog *>(dialog)->setDirectory(locked.path());
                       QMetaObject::invokeMethod(dialog, "accept");
                   },
                   [&warning](QDialog *dialog) {
                       warning = qobject_cast<QMessageBox *>(dialog)->text();
                       dialog->close();
                   },
                   [](QDialog *dialog) { dialog->reject(); }});
    clickInCollage("保存图片…");
    setWritable(locked.path(), true);
    QCOMPARE(warning, "无法保存拼图");
    QVERIFY(collageButton("保存图片…"));
}

#ifdef Q_OS_MACOS
// 编码器一次最多编码 8704 像素高的图片，更高的要分成几块，接起来看不出痕迹。
void CollageTest::longCollageCanBeSavedAsAvif()
{
    const auto picture = [](int height) {
        QImage image({301, height}, QImage::Format_RGB32);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const int light = std::abs(y % 400 - 200) + x / 8;
                image.setPixel(x, y, qRgb(light, light, 128));
            }
        }
        image.setColorSpace(QColorSpace::DisplayP3);
        return image;
    };
    openCollage({picture(4500), picture(4501)});
    QSettings().setValue("output/savesDirectly", true);
    QSettings().setValue("output/imageFormat", "avif");
    pressInCollage(QKeySequence::Save);
    QThreadPool::globalInstance()->waitForDone();
    const QImage saved = readAvif(QDir(m_imageDir).entryInfoList(QDir::Files).first().filePath());
    // 分块时宽和高只能是双数，最后一列和最后一行多写一遍。
    QCOMPARE(saved.size(), QSize(302, 9002));
    QCOMPARE_LT(averageDifference(saved.copy(0, 0, 301, 9001), copiedCollage()), 1);
    QCOMPARE_LT(averageDifference(saved.copy(301, 0, 1, 9002), saved.copy(300, 0, 1, 9002)), 2);
    QCOMPARE_LT(averageDifference(saved.copy(0, 9001, 302, 1), saved.copy(0, 9000, 302, 1)), 2);
}
#endif

// 几张长截图拼起来很长，最下面的也要画出来。
void CollageTest::longCollageIsComplete()
{
    const QImage tall = collagePicture({40, 20000}, 1);
    openCollage({tall, collagePicture({40, 18000}, 2)});
    QCOMPARE(difference(copiedCollage(), stackedPictures({tall, collagePicture({40, 18000}, 2)})), "");
}

// 画布下面显示的比例，和画布里看到的大小一致。
void CollageTest::zoomFollowsCanvas()
{
    openCollage({solidPicture({1600, 1000}, kRed)});
    const auto percent = [this] { return labelText("zoom").chopped(1).toDouble(); };
    const auto shownWidth = [this] { return shownInCollage(kRed).width(); };
    const double fitted = percent();
    QVERIFY(fitted < 50);
    QVERIFY(std::abs(shownWidth() - 16 * fitted) <= 16);
    QVERIFY(collageCanvas()->rect().contains(shownInCollage(kRed).adjusted(-10, -10, 10, 10)));

    clickButton(collage::collageWindow(), "缩小");
    QVERIFY(percent() < fitted);
    QVERIFY(std::abs(shownWidth() - 16 * percent()) <= 16);
    clickButton(collage::collageWindow(), "1:1");
    QCOMPARE(labelText("zoom"), "100%");
    QCOMPARE(shownInCollage(kRed).size(), collageCanvas()->size());
    QCOMPARE(buttonIn(collage::collageWindow(), "1:1")->toolTip(), "实际大小\n图片的一个像素对应屏幕的一个像素");
    clickButton(collage::collageWindow(), "放大");
    QCOMPARE(labelText("zoom"), "150%");
    clickButton(collage::collageWindow(), "看全图");
    QCOMPARE(percent(), fitted);
    // 只改变看到的大小。
    QCOMPARE(copiedCollage().size(), QSize(1600, 1000));
}

// 在边缘附近按住图片，手稍微动了一下还不算拖动，画布不滚动。
void CollageTest::slightMovementDoesNotScroll()
{
    openCollage({solidPicture({300, 1000}, kRed), solidPicture({300, 1000}, Qt::green)});
    clickButton(collage::collageWindow(), "1:1");
    QScrollBar *bar = collage::collageWindow()->findChild<collage::Canvas *>()->verticalScrollBar();
    const int middle = 500;
    bar->setValue(middle);
    const QPoint start(collageCanvas()->width() / 2, 34);
    QTest::mousePress(collageCanvas(), Qt::LeftButton, {}, start);
    const auto moveTo = [this](const QPoint &pos) {
        QTest::mouseEvent(QTest::MouseMove, collageCanvas(), Qt::LeftButton, {}, pos);
    };
    moveTo(start - QPoint(0, 6));
    QTest::qWait(100);
    QCOMPARE(bar->value(), middle);
    moveTo(start - QPoint(0, 30));
    QTRY_VERIFY(bar->value() < middle);
    QTest::mouseRelease(collageCanvas(), Qt::LeftButton, {}, start);
}

void CollageTest::closingAsksToSave_data()
{
    QTest::addColumn<QString>("choice");
    QTest::addColumn<bool>("saves");
    QTest::addColumn<bool>("closes");
    QTest::newRow("不保存") << "不保存" << false << true;
    QTest::newRow("取消") << "取消" << false << false;
    QTest::newRow("保存") << "保存图片…" << true << true;
    QTest::newRow("保存时又取消") << "保存图片…" << false << false;
}

// 关掉以后拼图不保留，所以没有保存的先问。只复制过不算保存。
void CollageTest::closingAsksToSave()
{
    QFETCH(QString, choice);
    QFETCH(bool, saves);
    QFETCH(bool, closes);
    openCollage(kPictures);
    copiedCollage();
    QString shown;
    QString path;
    QList<std::function<void(QDialog *)>> answers{answerMessage(choice, &shown)};
    if (saves)
        answers.append(saveInto(&path));
    else if (choice == "保存图片…")
        answers.append([](QDialog *dialog) { dialog->reject(); });
    frontLeft = false;
    answerDialogs(answers);
    pressInCollage(QKeySequence::Close);
    QCOMPARE(shown, "保存这张拼图吗？\n不保存的话，关掉以后就找不回来了。");
    QCOMPARE(frontLeft, closes);
    QTRY_COMPARE(collage::collageWindow() == nullptr, closes);
    QThreadPool::globalInstance()->waitForDone();
    if (saves)
        QCOMPARE(difference(QImage(path), stackedPictures(kPictures)), "");
    if (closes)
        openCollage();
    QCOMPARE(copiedCollage().isNull(), closes);
}

// 保存以后没有再改过，直接关闭。改过又撤销了也一样。
void CollageTest::savedCollageClosesDirectly()
{
    openCollage(kPictures);
    QString path;
    answerDialogs({saveInto(&path)});
    pressInCollage(QKeySequence::Save);
    pressInCollage(Qt::Key_Delete);
    QString shown;
    answerDialogs({answerMessage("取消", &shown)});
    QVERIFY(!collage::closeCollage());
    QCOMPARE(shown, "保存这张拼图吗？\n不保存的话，关掉以后就找不回来了。");
    QVERIFY(collage::collageWindow()->isVisible());

    pressInCollage(QKeySequence::Undo);
    QVERIFY(collage::closeCollage());
    QTRY_VERIFY(!collage::collageWindow());
}

// 正在问的时候重启或退出 Stasis，当作还没有同意关闭。
void CollageTest::closingTwiceAsksOnce()
{
    openCollage(kPictures);
    bool closed = true;
    answerDialogs({[&](QDialog *dialog) {
        closed = collage::closeCollage();
        dialog->reject();
    }});
    QVERIFY(!collage::closeCollage());
    QVERIFY(!closed);
    QVERIFY(collage::collageWindow()->isVisible());
}

// 浅色和深色外观下，序号、按钮和提示都看得清。
void CollageTest::windowIsReadable()
{
    const ScrollingPage page({600, 1300});
    for (const Qt::ColorScheme scheme : {Qt::ColorScheme::Light, Qt::ColorScheme::Dark}) {
        FakeAppearance::current->changeSystem(scheme);
        openCollage({page.content({0, 0, 600, 700}), page.content({0, 500, 600, 800})});
        // area 里最亮和最暗的地方差多少。
        const QImage shown = collage::collageWindow()->grab().toImage();
        const auto contrast = [&](const QWidget *widget, const QRect &area) {
            int darkest = 255;
            int brightest = 0;
            const QPoint corner = widget->mapTo(collage::collageWindow(), area.topLeft());
            for (int y = 0; y < area.height(); ++y) {
                for (int x = 0; x < area.width(); ++x) {
                    const int gray = qGray(shown.pixel(corner + QPoint(x, y)));
                    darkest = std::min(darkest, gray);
                    brightest = std::max(brightest, gray);
                }
            }
            return brightest - darkest;
        };
        const bool isDark = scheme == Qt::ColorScheme::Dark;
        QCOMPARE(qGray(shown.pixel(3, 3)) < 128, isDark);
        QVERIFY(contrast(collageList(), {2, 30, 20, 40}) > 120);
        const QWidget *panel = collage::collageWindow()->findChild<QWidget *>("suggestion");
        QCOMPARE(panel->findChild<QLabel *>()->width(), panel->findChild<QLabel *>()->sizeHint().width());
        for (const QWidget *widget :
             {static_cast<const QWidget *>(panel->findChild<QLabel *>()),
              static_cast<const QWidget *>(collageList()->findChildren<QAbstractButton *>().last()),
              static_cast<const QWidget *>(collageButton("复制图片")),
              static_cast<const QWidget *>(collageButton("看全图")),
              static_cast<const QWidget *>(collageButton("四边一起改"))})
            QVERIFY(contrast(widget, widget->rect().adjusted(4, 4, -4, -4)) > 100);
        delete collage::collageWindow();
    }
}

static const bool registered = registerTest<CollageTest>();

#include "CollageTest.moc"
