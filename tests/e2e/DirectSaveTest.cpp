#include "support/Fixture.h"
#include "support/VoiceOver.h"

#include "output/ImageOutput.h"

#include <QApplication>
#include <QClipboard>
#include <QImageReader>
#include <QLabel>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>

#include <cmath>
#include <csignal>
#include <ctime>

#ifdef Q_OS_MACOS
#include <sys/resource.h>
#endif

// 不弹出对话框，直接保存到设置好的文件夹。
class DirectSaveTest : public Fixture {
    Q_OBJECT

private slots:
    void directSavingCanBeChosen();
    void voiceOverCanChooseSaving();
    void imageIsSavedDirectly_data();
    void imageIsSavedDirectly();
    void copiedImageIsAlsoSaved_data();
    void copiedImageIsAlsoSaved();
    void directSavingKeepsExistingFiles();
    void directSavingDoesNotWait();
    void photoIsSavedQuickly_data();
    void photoIsSavedQuickly();
    void smallWebpIsCompressedMost();
    void directlySavedCaptureIsKept();
    void tooLongImageIsSavedDirectly();
    void pinIsSavedDirectly();
    void unsavedImageCanBeSavedElsewhere();
#ifdef Q_OS_MACOS
    void brokenImageIsNotLeft();
#endif
    void unsavedImagesWaitForCapture();

private:
    // 在设置的“截图”里勾选 name，再框选一次。
    void turnOnSaving(const QString &name);
    // 等后台写完，返回直接保存的图片，从旧到新。
    QStringList savedImages() const;
    // 直接保存的唯一一张图片，和导出的图片一样带有缩放比例。
    QImage savedImage() const;
};

namespace {

const QString kSaveDirectly = "直接保存，不弹出对话框";
const QString kSaveCopies = "复制时也保存一份";
const QRegularExpression kImageName("^截图 \\d{4}-\\d\\d-\\d\\d \\d\\d\\.\\d\\d\\.\\d\\d\\.png$");

} // namespace

void DirectSaveTest::turnOnSaving(const QString &name)
{
    openSettingsPage("截图");
    QCheckBox *option = settingsOption(name);
    QVERIFY2(option, qPrintable("没有选项：" + name));
    QTest::mouseClick(option, Qt::LeftButton, {}, QPoint(10, option->height() / 2));
    QVERIFY(option->isChecked());
    openWithSelection(gradientFrame());
}

QStringList DirectSaveTest::savedImages() const
{
    QThreadPool::globalInstance()->waitForDone();
    return QDir(m_imageDir).entryList(QDir::Files, QDir::Time | QDir::Reversed);
}

QImage DirectSaveTest::savedImage() const
{
    const QStringList names = savedImages();
    if (names.size() != 1)
        return {};
    QImage image = QImage(QDir(m_imageDir).filePath(names.first()));
    image.convertTo(QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(kScale);
    return image;
}

void DirectSaveTest::directSavingCanBeChosen()
{
    const auto shownFolder = [this] { return m_settings->findChild<QLabel *>("imageDirectory")->toolTip(); };
    // “保存到”这一行里颜色最深的地方有多深。
    const auto darkness = [this] {
        const QImage row = m_settings->findChild<QLabel *>("imageDirectory")->parentWidget()->grab().toImage();
        int darkest = 255;
        for (int y = 0; y < row.height(); ++y) {
            for (int x = 0; x < row.width() / 4; ++x)
                darkest = std::min(darkest, qGray(row.pixel(x, y)));
        }
        return 255 - darkest;
    };
    const auto click = [this](const QString &name) {
        QCheckBox *option = settingsOption(name);
        QTest::mouseClick(option, Qt::LeftButton, {}, QPoint(10, option->height() / 2));
    };
    // 没有选过时是系统的“图片”文件夹，两种都不用时改不了它。
    QSettings().remove("output/imageDirectory");
    openSettingsPage("截图");
    QVERIFY(settingsOption(kSaveDirectly) && !settingsOption(kSaveDirectly)->isChecked());
    QVERIFY(settingsOption(kSaveCopies) && !settingsOption(kSaveCopies)->isChecked());
    QCOMPARE(shownFolder(),
             QDir::toNativeSeparators(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)));
    const int unused = darkness();
    answerDialogs({[](QDialog *dialog) { dialog->reject(); }});
    clickPushButton(m_settings.get(), "更改…");
    QVERIFY(!QApplication::activeModalWidget());
    for (const QString &name : {kSaveDirectly, kSaveCopies}) {
        click(name);
        QVERIFY(darkness() > unused + 50);
        click(name);
        QCOMPARE(darkness(), unused);
    }

    click(kSaveDirectly);
    const QString before = shownFolder();
    // 前面安排的取消用在这里。
    clickPushButton(m_settings.get(), "更改…");
    QCOMPARE(shownFolder(), before);
    QTemporaryDir directory;
    answerDialogs({[&](QDialog *dialog) {
        qobject_cast<QFileDialog *>(dialog)->setDirectory(directory.path());
        QMetaObject::invokeMethod(dialog, "accept");
    }});
    clickPushButton(m_settings.get(), "更改…");
    QCOMPARE(shownFolder(), QDir::toNativeSeparators(directory.path()));

    // 重新打开设置，选好的还在。
    openSettingsPage("截图");
    QVERIFY(settingsOption(kSaveDirectly)->isChecked());
    QVERIFY(!settingsOption(kSaveCopies)->isChecked());
    QCOMPARE(shownFolder(), QDir::toNativeSeparators(directory.path()));
    openWithSelection();
    clickButton(toolbar(), "保存");
    QCOMPARE(savedImages(), QStringList());
    QCOMPARE(QDir(directory.path()).entryList(QDir::Files).size(), 1);
}

// 旁白切换选项时不经过鼠标点击，也要马上生效。
void DirectSaveTest::voiceOverCanChooseSaving()
{
    openSettingsPage("截图");
    const QWidget *directory = m_settings->findChild<QLabel *>("imageDirectory")->parentWidget();
    for (const QString &name : {kSaveDirectly, kSaveCopies}) {
        toggleByVoiceOver(settingsOption(name));
        QVERIFY2(directory->isEnabled(), qPrintable("没有生效：" + name));
        toggleByVoiceOver(settingsOption(name));
        QVERIFY2(!directory->isEnabled(), qPrintable("没有生效：" + name));
    }
    toggleByVoiceOver(settingsOption(kSaveDirectly));
    openWithSelection();
    clickButton(toolbar(), "保存");
    QCOMPARE(savedImages().size(), 1);
    openSettingsPage("截图");
    toggleByVoiceOver(settingsOption(kSaveCopies));
    openWithSelection();
    clickButton(toolbar(), "复制");
    QCOMPARE(savedImages().size(), 2);
}

void DirectSaveTest::imageIsSavedDirectly_data()
{
    QTest::addColumn<bool>("isLong");
    QTest::addColumn<bool>("usesKey");
    QTest::newRow("按钮") << false << false;
    QTest::newRow("快捷键") << false << true;
    QTest::newRow("长截图的按钮") << true << false;
    QTest::newRow("长截图的快捷键") << true << true;
}

void DirectSaveTest::imageIsSavedDirectly()
{
    QFETCH(bool, isLong);
    QFETCH(bool, usesKey);
    turnOnSaving(kSaveDirectly);
    // 标注也在里面。
    QVERIFY(openTool(toolSpec(Tool::Rectangle)));
    drag(m_overlay, {200, 150}, {301, 251});
    closeTool();
    QImage image = exported();
    ScrollingPage page;
    if (isLong) {
        startLongCapture(page);
        page.scrollTo({0, 500});
        image = page.content(page.visible(kSelection, {}).adjusted(0, 0, 0, 500));
    }
    QGuiApplication::clipboard()->setText("原来的内容");
    QWidget *bar = isLong ? scrollToolbar() : toolbar();
    QSignalSpy finished(m_session.get(), &CaptureSession::finished);
    previousAppRestored = false;
    if (usesKey)
        QTest::keySequence(isLong ? bar : m_overlay, QKeySequence::Save);
    else
        clickButton(bar, "保存");
    // 截图界面马上关闭，回到原来的程序，不弹出对话框。
    QCOMPARE(finished.count(), 1);
    QTRY_VERIFY(!m_overlay->isVisible() && !scrollToolbar());
    QVERIFY(previousAppRestored);
    QVERIFY(!QApplication::activeModalWidget());

    QCOMPARE(savedImages().size(), 1);
    QVERIFY2(kImageName.match(savedImages().first()).hasMatch(), qPrintable(savedImages().first()));
    const QImage saved = savedImage();
    QCOMPARE(difference(saved, image), "");
    QCOMPARE(saved.colorSpace(), QColorSpace(QColorSpace::DisplayP3));
    QCOMPARE(qRound(saved.dotsPerMeterX() * 0.0254), kImageDpi);
    QCOMPARE(QGuiApplication::clipboard()->text(), "原来的内容");
}

void DirectSaveTest::copiedImageIsAlsoSaved_data()
{
    QTest::addColumn<QString>("way");
    for (const char *way : {"按钮", "快捷键", "回车", "双击"})
        QTest::newRow(way) << way;
}

void DirectSaveTest::copiedImageIsAlsoSaved()
{
    QFETCH(QString, way);
    turnOnSaving(kSaveCopies);
    const QImage image = exported();
    QGuiApplication::clipboard()->clear();
    QSignalSpy finished(m_session.get(), &CaptureSession::finished);
    if (way == "按钮")
        clickButton(toolbar(), "复制");
    else if (way == "快捷键")
        QTest::keySequence(m_overlay, QKeySequence::Copy);
    else if (way == "回车")
        QTest::keyClick(m_overlay, Qt::Key_Return);
    else
        doubleClick(m_overlay, kSelection.center());
    QCOMPARE(finished.count(), 1);
    QCOMPARE(QGuiApplication::clipboard()->image(), image);
    QCOMPARE(savedImages().size(), 1);
    QVERIFY2(kImageName.match(savedImages().first()).hasMatch(), qPrintable(savedImages().first()));
    QCOMPARE(difference(savedImage(), image), "");

    // 只在截图界面里复制时保存。
    copiedPin(pinSelection(gradientFrame()));
    QCOMPARE(savedImages().size(), 1);
    // 点保存时仍然弹出对话框。
    openWithSelection();
    bool asked = false;
    saveWith([&](QFileDialog *dialog) {
        asked = true;
        dialog->reject();
    });
    QVERIFY(asked);
    QCOMPARE(savedImages().size(), 1);
}

void DirectSaveTest::directSavingKeepsExistingFiles()
{
    turnOnSaving(kSaveDirectly);
    const QDir directory(m_imageDir);
    // 接下来几秒的名字都有了。
    QStringList existing;
    const QDateTime now = QDateTime::currentDateTime();
    for (int second = 0; second < 20; ++second) {
        existing.append(now.addSecs(second).toString("'截图 'yyyy-MM-dd HH.mm.ss'.png'"));
        QFile file(directory.filePath(existing.last()));
        QVERIFY(file.open(QFile::WriteOnly));
        file.write("原来的文件");
    }
    PinnedImage *pin = pinSelection(gradientFrame());
    const QImage image = copiedPin(pin);
    // 同一秒里保存两张。
    QVERIFY(QTest::qWaitFor([] { return QTime::currentTime().msec() < 200; }));
    choosePinMenu(pin, "保存图片");
    choosePinMenu(pin, "保存图片");
    QStringList names = savedImages();
    QCOMPARE(names.size(), existing.size() + 2);
    for (const QString &name : std::as_const(existing)) {
        QFile file(directory.filePath(name));
        QVERIFY(file.open(QFile::ReadOnly));
        QCOMPARE(file.readAll(), "原来的文件");
        names.removeOne(name);
    }
    names.sort();
    const QString name = names.first().section(" (", 0, 0);
    QCOMPARE(names, (QStringList{name + " (2).png", name + " (3).png"}));
    QVERIFY(existing.contains(name + ".png"));
    for (const QString &added : std::as_const(names))
        QCOMPARE(QImage(directory.filePath(added)).size(), image.size());
}

// 保存大图片要好几秒，不用等它写完就能开始下一次截图。
void DirectSaveTest::directSavingDoesNotWait()
{
    turnOnSaving(kSaveDirectly);
    const QImage image = exported();
    BusyThreads busy;
    clickButton(toolbar(), "保存");
    openWithSelection(grayFrame());
    QTest::keyClick(m_overlay, Qt::Key_Return);
    QCOMPARE(QDir(m_imageDir).entryList(QDir::Files), QStringList());
    busy.release();
    QCOMPARE(difference(savedImage(), image), "");
}

void DirectSaveTest::photoIsSavedQuickly_data()
{
    QTest::addColumn<QSize>("size");
    // 交给 Qt 保存时的画质，压缩得最仔细，也没有损失。
    QTest::addColumn<int>("quality");
    QTest::newRow("PNG") << QSize(2000, 1500) << -1;
    QTest::newRow("WebP") << QSize(5120, 2880) << 100;
}

// 照片多的图片，仔细压缩要好几秒。压缩得快一些，画面仍然没有损失，文件只大一点。
void DirectSaveTest::photoIsSavedQuickly()
{
    QFETCH(QSize, size);
    QFETCH(int, quality);
    chooseOption("截图", QTest::currentDataTag());
    QImage photo(size, QImage::Format_RGB32);
    photo.setColorSpace(QColorSpace::DisplayP3);
    QRandomGenerator random(1);
    for (int y = 0; y < photo.height(); ++y) {
        for (int x = 0; x < photo.width(); ++x) {
            // 照片里的噪点主要是明暗不同，三个颜色一起变。
            const int noise = random.bounded(9);
            const auto channel = [noise](double phase) { return int(128 + 90 * std::sin(phase)) + noise; };
            photo.setPixel(x, y, qRgb(channel(x * 0.004), channel(y * 0.005), channel((x + y) * 0.003)));
        }
    }
    // 只算本程序用的处理器时间，不受同时运行的其他测试影响。
    const auto cost = [](const std::function<void()> &action) {
        const std::clock_t start = std::clock();
        action();
        return std::clock() - start;
    };
    const QString usual = m_dataDir.filePath("仔细压缩");
    const std::clock_t usualCost =
        cost([&] { QVERIFY(photo.save(usual, qPrintable(QString(QTest::currentDataTag())), quality)); });

    turnOnSaving(kSaveDirectly);
    openCollage({photo});
    const std::clock_t savingCost = cost([&] {
        pressInCollage(QKeySequence::Save);
        QCOMPARE(savedImages().size(), 1);
    });
    const QString path = QDir(m_imageDir).filePath(savedImages().first());
    QCOMPARE(difference(QImage(path), photo), "");
    QVERIFY2(savingCost * 1.5 < usualCost, qPrintable(QString("%1 %2").arg(savingCost).arg(usualCost)));
    const qint64 fileSize = QFileInfo(path).size();
    const qint64 usualSize = QFileInfo(usual).size();
    QVERIFY2(fileSize < usualSize * 1.3, qPrintable(QString("%1 %2").arg(fileSize).arg(usualSize)));
}

// 很快就能压缩完的图片，存成 WebP 时压缩到最小。透明的部分和颜色都不变。
void DirectSaveTest::smallWebpIsCompressedMost()
{
    chooseOption("截图", "WebP");
    turnOnSaving(kSaveDirectly);
    openCollage({gradientFrame().image, plainFrame().image.copy(0, 0, 300, 200)});
    QTest::mouseClick(colorButtons(collage::collageWindow())[0], Qt::LeftButton);
    const QImage image = copiedCollage();
    QCOMPARE(image.pixelColor(image.width() - 1, image.height() - 1).alpha(), 0);
    pressInCollage(QKeySequence::Save);
    QCOMPARE(savedImages().size(), 1);
    const QString path = QDir(m_imageDir).filePath(savedImages().first());
    const QImage saved(path);
    QCOMPARE(saved.colorSpace(), QColorSpace(QColorSpace::DisplayP3));
    QCOMPARE(difference(saved.convertToFormat(image.format()), image), "");
    const QString smallest = m_dataDir.filePath("仔细压缩");
    QVERIFY(saved.save(smallest, "WebP", 100));
    const qint64 fileSize = QFileInfo(path).size();
    const qint64 smallestSize = QFileInfo(smallest).size();
    QVERIFY2(fileSize <= smallestSize * 1.01, qPrintable(QString("%1 %2").arg(fileSize).arg(smallestSize)));
}

void DirectSaveTest::directlySavedCaptureIsKept()
{
    turnOnSaving(kSaveDirectly);
    const QImage image = exported();
    clickButton(toolbar(), "保存");
    open({plainFrame()});
    showEarlier();
    QCOMPARE(difference(exported(), image), "");
}

// 默认的格式存不下这么长的图片时，直接保存成 PNG。
void DirectSaveTest::tooLongImageIsSavedDirectly()
{
    chooseOption("截图", "WebP");
    turnOnSaving(kSaveDirectly);
    clickButton(toolbar(), "保存");
    QCOMPARE(savedImages().size(), 1);
    QVERIFY2(savedImages().first().endsWith(".webp"), qPrintable(savedImages().first()));
    QCOMPARE(QImageReader::imageFormat(QDir(m_imageDir).filePath(savedImages().first())), "webp");

    QVERIFY(QFile::remove(QDir(m_imageDir).filePath(savedImages().first())));
    ScrollingPage page({1360, 17000});
    startLongCapture(page);
    page.scrollTo({0, 15800}, 400);
    clickButton(scrollToolbar(), "保存");
    QCOMPARE(savedImages().size(), 1);
    QVERIFY2(kImageName.match(savedImages().first()).hasMatch(), qPrintable(savedImages().first()));
    QCOMPARE(savedImage().size(), QSize(1000, 16400));
}

void DirectSaveTest::pinIsSavedDirectly()
{
    turnOnSaving(kSaveDirectly);
    PinnedImage *pin = pinSelection(gradientFrame());
    const QImage image = copiedPin(pin);
    // 不弹出对话框，所以留在正在使用的程序里，菜单里也没有省略号。
    appActivated = false;
    choosePinMenu(pin, "保存图片");
    QVERIFY(!appActivated);
    QCOMPARE(difference(savedImage(), image), "");
    QVERIFY(pin->isVisible());
}

// 文件夹写不进去时（例如移动硬盘拔掉了），图片不丢，让用户另选位置，直到存好或者取消。
void DirectSaveTest::unsavedImageCanBeSavedElsewhere()
{
    QTemporaryDir locked;
    QTemporaryDir directory;
    QStringList warnings;
    QStringList names;
    bool inFront = true;
    const auto closeWarning = [&](QDialog *dialog) {
        // 本程序要先到前台，否则提示可能被别的窗口挡住。
        inFront = inFront && appActivated && !previousAppRestored;
        auto *box = qobject_cast<QMessageBox *>(dialog);
        warnings.append(box->text() + box->informativeText());
        box->close();
    };
    const auto chooseIn = [&](const QTemporaryDir &folder) {
        return [&](QDialog *dialog) {
            auto *files = qobject_cast<QFileDialog *>(dialog);
            names.append(fileName(files));
            files->setDirectory(folder.path());
            QMetaObject::invokeMethod(files, "accept");
        };
    };
    turnOnSaving(kSaveDirectly);
    const QImage image = exported();
    QVERIFY(QDir(m_imageDir).removeRecursively());
    setWritable(locked.path(), false);
    answerDialogs({closeWarning, chooseIn(locked), closeWarning, chooseIn(directory)});
    clickButton(toolbar(), "保存");
    // 截图时在前台，现在回到了原来的程序。
    QVERIFY(previousAppRestored);
    appActivated = false;
    previousAppRestored = false;
    QTRY_VERIFY(previousAppRestored);
    QThreadPool::globalInstance()->waitForDone();
    setWritable(locked.path(), true);
    QVERIFY(inFront);
    QCOMPARE(warnings.size(), 2);
    QVERIFY2(warnings[0].startsWith("无法保存截图") && warnings[0].contains(QDir::toNativeSeparators(m_imageDir)),
             qPrintable(warnings[0]));
    QVERIFY2(warnings[1].contains(QDir::toNativeSeparators(locked.path())), qPrintable(warnings[1]));
    // 对话框里的文件名还是截图时的时间。
    QVERIFY2(kImageName.match(names.first()).hasMatch(), qPrintable(names.first()));
    QCOMPARE(names, QStringList(2, names.first()));
    QImage saved = QImage(directory.filePath(names.first())).convertToFormat(image.format());
    saved.setDevicePixelRatio(kScale);
    QCOMPARE(difference(saved, image), "");
    // 不自己重新建立文件夹，移动硬盘接回来以后会认不出原来的。
    QVERIFY(!QDir(m_imageDir).exists());
}

#ifdef Q_OS_MACOS
// 磁盘满了，文件只写了一半。Windows 上没有办法模拟。
void DirectSaveTest::brokenImageIsNotLeft()
{
    turnOnSaving(kSaveDirectly);
    // 每个文件最多写 100 个字节，再多就写不进去，和磁盘满了一样。
    rlimit limit{};
    getrlimit(RLIMIT_FSIZE, &limit);
    const rlim_t usual = std::exchange(limit.rlim_cur, 100);
    // 默认会让程序退出。
    std::signal(SIGXFSZ, SIG_IGN);
    setrlimit(RLIMIT_FSIZE, &limit);
    QString warning;
    bool canceled = false;
    answerDialogs({[&](QDialog *dialog) {
                       warning = qobject_cast<QMessageBox *>(dialog)->text();
                       dialog->close();
                   },
                   [&](QDialog *dialog) {
                       dialog->reject();
                       canceled = true;
                   }});
    clickButton(toolbar(), "保存");
    const bool isFinished = QTest::qWaitFor([&] { return canceled; });
    limit.rlim_cur = usual;
    setrlimit(RLIMIT_FSIZE, &limit);
    QVERIFY(isFinished);
    QCOMPARE(warning, "无法保存截图");
    QCOMPARE(savedImages(), QStringList());
}
#endif

// 截图界面盖住整个屏幕，这时弹出的对话框看不到，也没法继续截图。
void DirectSaveTest::unsavedImagesWaitForCapture()
{
    turnOnSaving(kSaveDirectly);
    QVERIFY(QDir(m_imageDir).removeRecursively());
    QStringList titles;
    bool captureEnded = false;
    bool onTime = true;
    const auto close = [&](QDialog *dialog) {
        onTime = onTime && captureEnded && output::isAskingAboutUnsaved();
        const auto *box = qobject_cast<QMessageBox *>(dialog);
        titles.append(box ? box->text() : dialog->windowTitle());
        dialog->reject();
    };
    answerDialogs({close, close, close, close});

    BusyThreads busy;
    clickButton(toolbar(), "保存");
    // Application 在开始和结束截图时这样通知。
    output::setCapturing(true);
    openWithSelection(gradientFrame());
    busy.release();
    QTest::qWait(100);
    QCOMPARE(titles, QStringList());
    QVERIFY(!output::isAskingAboutUnsaved());

    // 第二张也没能写入，和第一张依次提示。
    clickButton(toolbar(), "保存");
    previousAppRestored = false;
    captureEnded = true;
    output::setCapturing(false);
    QTRY_COMPARE(titles.size(), 4);
    QTRY_VERIFY(previousAppRestored);
    QCOMPARE(titles, (QStringList{"无法保存截图", "保存截图", "无法保存截图", "保存截图"}));
    QVERIFY(onTime);
    QVERIFY(!output::isAskingAboutUnsaved());
}

static const bool registered = registerTest<DirectSaveTest>();

#include "DirectSaveTest.moc"
