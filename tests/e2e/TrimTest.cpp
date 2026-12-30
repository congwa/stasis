#include "support/Fixture.h"
#include "support/VoiceOver.h"

#include "app/Application.h"
#include "output/RecordingOutput.h"
#include "trim/Timeline.h"

#include <QCloseEvent>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSignalSpy>

#include <algorithm>

using platform::TimeRange;
using trim::Timeline;

// 剪辑录好的 MP4：录制时的“完成并剪辑”按钮，时间轴，预览，保存。
class TrimTest : public Fixture {
    Q_OBJECT

private slots:
    void recordingCanOpenTrim_data();
    void recordingCanOpenTrim();
    void headAndTailAreCut();
    void middleIsCutOnRelease();
    void cutsCanBeRestoredAndAdjusted();
    void tinyPartsAreIgnored();
    void cutsCanBeUndone();
    void playbackSkipsCuts();
    void frameIsShownWherePicked();
    void trimmedRecordingReplacesOriginal();
    void originalIsKeptWithoutTrash();
    void folderCanStayClosed();
    void savingCanBeCanceled();
    void closingStopsReading();
    void leavingStopsSaving_data();
    void leavingStopsSaving();
    void failedSavingKeepsEverything();
    void unreadableRecordingIsReported();
    void recordingIsOpenedOnce();
    void timelineShowsRecording();
    void lastRecordingIsInMenu();

private:
    // 录一段 time 毫秒的视频并点 button 结束，返回保存在哪里。
    QString record(qint64 time = kDuration, const QString &format = "MP4", const QString &button = "完成");
    // 录一段并打开剪辑窗口，等时间轴上的缩略图显示出来。
    QString openTrim(qint64 duration = kDuration);
    static QList<trim::TrimWindow *> windows();
    static trim::TrimWindow *window() { return windows().value(0); }
    static Timeline *timeline() { return window()->findChild<Timeline *>(); }
    static QString text(const QString &name) { return window()->findChild<QLabel *>(name)->text(); }
    static QPushButton *button(const QString &text);
    // 缩略图上时间 time 的位置。
    static QPoint at(qint64 time) { return {qRound(timeline()->xOf(time)), kStripY}; }
    static void dragTime(const QPoint &from, const QPoint &to) { drag(timeline(), from, to); }
    static void press(const QKeySequence &keys) { QTest::keySequence(window(), keys); }
    // 点“保存”，返回留下的几段。
    static QList<TimeRange> kept();
    static QColor colorAt(const QPoint &pos)
    {
        return timeline()->grab().toImage().pixelColor(pos * timeline()->devicePixelRatio());
    }
    static QByteArray contents(const QString &path);
    // 菜单栏图标的菜单，要先创建 Application。
    static QMenu *applicationMenu();

    static constexpr qint64 kDuration = 42000;
    // 刻度和缩略图正中的高度。
    static constexpr int kRulerY = 44;
    static constexpr int kStripY = 84;
};

QString TrimTest::record(qint64 time, const QString &format, const QString &button)
{
    // 文件名里的时间精确到秒，上一段留着时会重名。
    for (const QString &file : QDir(m_recordingDir).entryList(QDir::Files))
        QFile::remove(QDir(m_recordingDir).filePath(file));
    openRecorder({format});
    clickButton(recordingBar(), "开始录制");
    FakeRecording::send(FakeRecording::blank(), 0);
    FakeRecording::send(FakeRecording::blank(), time);
    QSignalSpy finished(m_session.get(), &CaptureSession::finished);
    clickButton(recordingBar(), button);
    [[maybe_unused]] const bool isFinished = finished.wait();
    const QStringList files = QDir(m_recordingDir).entryList(QDir::Files);
    return files.isEmpty() ? QString() : QDir(m_recordingDir).filePath(files.first());
}

QString TrimTest::openTrim(qint64 duration)
{
    const QString path = record(kDuration, "MP4", "完成并剪辑");
    FakeVideo::open(duration);
    QThreadPool::globalInstance()->waitForDone();
    QCoreApplication::processEvents();
    return path;
}

QList<trim::TrimWindow *> TrimTest::windows()
{
    QList<trim::TrimWindow *> found;
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (auto *window = qobject_cast<trim::TrimWindow *>(widget); window && window->isVisible())
            found.append(window);
    }
    return found;
}

QPushButton *TrimTest::button(const QString &text)
{
    const auto buttons = window()->findChildren<QPushButton *>();
    const auto found = std::ranges::find_if(buttons, [&](const auto *item) { return item->text() == text; });
    return found == buttons.end() ? nullptr : *found;
}

QList<TimeRange> TrimTest::kept()
{
    QTest::mouseClick(button("保存"), Qt::LeftButton);
    return FakeVideoExport::current ? FakeVideoExport::current->kept : QList<TimeRange>();
}

QByteArray TrimTest::contents(const QString &path)
{
    QFile file(path);
    return file.open(QFile::ReadOnly) ? file.readAll() : QByteArray();
}

QMenu *TrimTest::applicationMenu()
{
    QMenu *menu = nullptr;
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (auto *found = qobject_cast<QMenu *>(widget); found && !found->parentWidget())
            menu = found;
    }
    return menu;
}

// 拖动的位置换算成时间时，差不到一个像素。
static bool isNear(const QList<TimeRange> &actual, const QList<TimeRange> &expected)
{
    const auto near = [](const TimeRange &a, const TimeRange &b) {
        return std::abs(a.start - b.start) <= 60 && std::abs(a.end - b.end) <= 60;
    };
    const bool isSame = std::ranges::equal(actual, expected, near);
    if (!isSame) {
        for (const TimeRange &range : actual)
            qWarning() << range.start << range.end;
    }
    return isSame;
}

void TrimTest::recordingCanOpenTrim_data()
{
    QTest::addColumn<QString>("format");
    QTest::addColumn<bool>("canTrim");
    QTest::newRow("MP4") << "MP4" << true;
    // 系统打不开这两种，不显示“完成并剪辑”。
    QTest::newRow("WebM") << "WebM" << false;
    QTest::newRow("GIF") << "GIF" << false;
}

void TrimTest::recordingCanOpenTrim()
{
    QFETCH(QString, format);
    QFETCH(bool, canTrim);
    openRecorder({format});
    clickButton(recordingBar(), "开始录制");
    QCOMPARE(buttonIn(recordingBar(), "完成并剪辑") != nullptr, canTrim);
    FakeRecording::send(FakeRecording::blank(), 0);
    FakeRecording::send(FakeRecording::blank(), kDuration);
    QSignalSpy finished(m_session.get(), &CaptureSession::finished);
    clickButton(recordingBar(), "完成");
    QVERIFY(finished.wait());
    const QStringList files = QDir(m_recordingDir).entryList(QDir::Files);
    QCOMPARE(files.size(), 1);
    const QString saved = QDir(m_recordingDir).filePath(files.first());
    QVERIFY(saved.endsWith('.' + format.toLower()));
    QCOMPARE(shownInFolder, QStringList{saved});
    QVERIFY(windows().isEmpty());
    if (!canTrim) {
        QCOMPARE(output::lastRecording(), "");
        return;
    }
    QCOMPARE(output::lastRecording(), saved);

    // 点“完成并剪辑”存好以后直接打开剪辑窗口，先不打开文件夹，也不把前台还给上一个程序。
    shownInFolder.clear();
    previousAppRestored = false;
    const QString path = record(kDuration, "MP4", "完成并剪辑");
    QVERIFY(shownInFolder.isEmpty());
    QVERIFY(!previousAppRestored);
    QCOMPARE(windows().size(), 1);
    QCOMPARE(window()->path(), path);
    QCOMPARE(window()->windowTitle(), "剪辑录屏 " + QFileInfo(path).fileName());
    QCOMPARE(FakeVideo::current->path, path);
    // 画面占满时间轴上面的地方。
    QCOMPARE(FakeVideo::current->view->width(), window()->width());
    // 还没有打开时不能剪，也不会出错。
    timeline()->grab();
    QVERIFY(!timeline()->isEnabled() && !button("保存")->isEnabled());
}

void TrimTest::headAndTailAreCut()
{
    openTrim();
    QCOMPARE(text("kept"), "剪完 00:42");
    QCOMPARE(text("original"), "原来 00:42");
    // 什么都没有剪时不用保存。
    QVERIFY(!button("保存")->isEnabled());

    const QImage before = timeline()->grab().toImage();
    QTest::mousePress(timeline(), Qt::LeftButton, {}, at(0) - QPoint(6, 0));
    QTest::mouseMove(timeline(), at(4200));
    // 拖动时上面写着剪掉多少，画面是剪切的地方。
    const QRect tip(QPoint(at(4200).x() - 60, 0), QSize(120, 34));
    QVERIFY(before.copy(tip) != timeline()->grab().toImage().copy(tip));
    QVERIFY(std::abs(FakeVideo::current->now - 4200) <= 60);
    QCOMPARE(text("kept"), "剪完 00:38");
    QTest::mouseRelease(timeline(), Qt::LeftButton, {}, at(4200));
    QTest::mousePress(timeline(), Qt::LeftButton, {}, at(kDuration) + QPoint(6, 0));
    QTest::mouseMove(timeline(), at(37500));
    const QRect tailTip(QPoint(at(37500).x() - 60, 0), QSize(120, 34));
    QVERIFY(before.copy(tailTip) != timeline()->grab().toImage().copy(tailTip));
    QTest::mouseRelease(timeline(), Qt::LeftButton, {}, at(37500));
    QCOMPARE(text("kept"), "剪完 00:33");
    QVERIFY(button("保存")->isEnabled());
    // 还能接着拖。
    dragTime(at(37500) + QPoint(6, 0), at(40000));
    QVERIFY(isNear(kept(), {{4200, 40000}}));
}

void TrimTest::middleIsCutOnRelease()
{
    openTrim();
    QTest::mousePress(timeline(), Qt::LeftButton, {}, at(16000));
    QTest::mouseMove(timeline(), at(23000));
    // 松手以前是红色的，还没有剪。
    QVERIFY(colorAt(at(19000) + QPoint(0, -29)).red() > 180 && colorAt(at(19000) + QPoint(0, -29)).blue() < 100);
    QCOMPARE(text("kept"), "剪完 00:42");
    QTest::mouseRelease(timeline(), Qt::LeftButton, {}, at(23000));
    QCOMPARE(text("kept"), "剪完 00:35");
    QVERIFY(isNear(kept(), {{0, 16000}, {23000, kDuration}}));
    window()->close();

    // 从右往左拖也一样，和剪掉的重叠时连成一段。
    openTrim();
    dragTime(at(30000), at(25000));
    dragTime(at(20000), at(27000));
    QVERIFY(isNear(kept(), {{0, 20000}, {30000, kDuration}}));
}

void TrimTest::cutsCanBeRestoredAndAdjusted()
{
    openTrim();
    dragTime(at(16000), at(23000));
    dragTime(at(30000), at(31000));
    // 拖两边微调，剪掉多少写在这一段里，上面还是原来的提示。
    const QImage before = timeline()->grab().toImage();
    QTest::mousePress(timeline(), Qt::LeftButton, {}, at(16000));
    QTest::mouseMove(timeline(), at(14000));
    const QRect tip(0, 0, timeline()->width(), 20);
    QCOMPARE(timeline()->grab().toImage().copy(tip), before.copy(tip));
    QTest::mouseRelease(timeline(), Qt::LeftButton, {}, at(14000));
    dragTime(at(23000), at(25000));
    QCOMPARE(text("kept"), "剪完 00:30");
    // 点中间就恢复，没有移动，也不会换画面。
    hover(timeline(), at(18000));
    QCOMPARE(timeline()->cursor().shape(), Qt::PointingHandCursor);
    hover(timeline(), at(14000));
    QCOMPARE(timeline()->cursor().shape(), Qt::SizeHorCursor);
    hover(timeline(), at(10000));
    QCOMPARE(timeline()->cursor().shape(), Qt::ArrowCursor);
    QTest::mouseClick(timeline(), Qt::LeftButton, {}, at(18000));
    QVERIFY(isNear(kept(), {{0, 30000}, {31000, kDuration}}));
}

// 手抖拖出的一小段不算，留下的太短时也不剪。
void TrimTest::tinyPartsAreIgnored()
{
    openTrim(3000);
    dragTime(at(1000), at(1000) + QPoint(QApplication::startDragDistance(), 0));
    QVERIFY(!button("保存")->isEnabled());
    // 离两边很近时连同边上的一起剪掉。
    dragTime(at(100), at(1000));
    dragTime(at(2000), at(2900));
    QCOMPARE(text("kept"), "剪完 00:01");
    dragTime(at(1200), at(1800));
    QVERIFY(isNear(kept(), {{1000, 2000}}));
}

void TrimTest::cutsCanBeUndone()
{
    openTrim();
    press(QKeySequence::Undo);
    dragTime(at(16000), at(23000));
    dragTime(at(0) - QPoint(6, 0), at(4000));
    QCOMPARE(text("kept"), "剪完 00:31");
    // 一次拖动是一步。
    press(QKeySequence::Undo);
    QCOMPARE(text("kept"), "剪完 00:35");
    press(QKeySequence::Undo);
    QCOMPARE(text("kept"), "剪完 00:42");
    QVERIFY(!button("保存")->isEnabled());
    press(QKeySequence::Redo);
    QCOMPARE(text("kept"), "剪完 00:35");
    // 又剪了一次，就不能再重做。
    dragTime(at(30000), at(32000));
    press(QKeySequence::Redo);
    QCOMPARE(text("kept"), "剪完 00:33");
}

void TrimTest::playbackSkipsCuts()
{
    openTrim();
    dragTime(at(0) - QPoint(6, 0), at(4000));
    dragTime(at(16000), at(23000));
    dragTime(at(kDuration) + QPoint(6, 0), at(40000));
    auto *playButton = window()->findChild<QToolButton *>();
    const auto near = [](qint64 a, qint64 b) { return std::abs(a - b) <= 60; };

    // 停在最后时从头开始。
    QTest::mouseClick(playButton, Qt::LeftButton);
    QVERIFY(FakeVideo::current->isPlaying);
    QVERIFY(near(FakeVideo::current->now, 4000));
    FakeVideo::current->now = 10000;
    QTRY_COMPARE(timeline()->position(), 10000);
    // 放到剪掉的地方，跳到它后面。
    FakeVideo::current->now = 16500;
    QTRY_VERIFY(near(FakeVideo::current->now, 23000));
    QTRY_VERIFY(near(timeline()->position(), 23000));
    QVERIFY(FakeVideo::current->isPlaying);
    // 放完停在结尾。
    FakeVideo::current->now = 40500;
    QTRY_VERIFY(!FakeVideo::current->isPlaying);
    QVERIFY(near(timeline()->position(), 40000));

    // 空格也能播放和暂停。
    press(Qt::Key_Space);
    QVERIFY(FakeVideo::current->isPlaying);
    press(Qt::Key_Space);
    QVERIFY(!FakeVideo::current->isPlaying);
}

void TrimTest::frameIsShownWherePicked()
{
    openTrim();
    press(Qt::Key_Space);
    // 点一下时间轴就停下来，显示那里的画面。
    QTest::mouseClick(timeline(), Qt::LeftButton, {}, at(9000));
    QVERIFY(!FakeVideo::current->isPlaying);
    QVERIFY(std::abs(FakeVideo::current->now - 9000) <= 60);
    // 右键没有作用。
    QTest::mouseClick(timeline(), Qt::RightButton, {}, at(20000));
    QVERIFY(std::abs(FakeVideo::current->now - 9000) <= 60);
    // 在刻度上拖动只换画面，不剪。
    dragTime({at(9000).x(), kRulerY}, {at(20000).x(), kRulerY});
    QVERIFY(std::abs(FakeVideo::current->now - 20000) <= 60);
    QVERIFY(!button("保存")->isEnabled());
    // 方向键一次移动一帧。
    const qint64 picked = FakeVideo::current->now;
    press(Qt::Key_Right);
    QCOMPARE(FakeVideo::current->now, picked + 33);
    press(Qt::Key_Left);
    press(Qt::Key_Left);
    QCOMPARE(FakeVideo::current->now, picked - 33);
}

// 存好以后关上窗口，打开所在的文件夹，原来的在废纸篓里。
void TrimTest::trimmedRecordingReplacesOriginal()
{
    const QString path = openTrim();
    dragTime(at(16000), at(23000));
    // 剪好的先放在别处，做完才换掉原来的。
    QVERIFY(isNear(kept(), {{0, 16000}, {23000, kDuration}}));
    QCOMPARE(FakeVideoExport::current->path, path);
    QVERIFY(QFileInfo(FakeVideoExport::current->target).dir() != QFileInfo(path).dir());
    QCOMPARE(text("progress"), "正在保存 0%");
    FakeVideoExport::current->onProgress(62);
    QCOMPARE(text("progress"), "正在保存 62%");
    QCOMPARE(window()->findChild<QProgressBar *>()->value(), 62);
    // 保存时不能再剪。
    QVERIFY(!timeline()->isEnabled());
    press(QKeySequence::Undo);
    QCOMPARE(text("kept"), "剪完 00:35");
    QCOMPARE(contents(path), "mp4");

    frontLeft = false;
    FakeVideoExport::finish();
    QVERIFY(windows().isEmpty());
    QVERIFY(frontLeft);
    QVERIFY(!FakeVideoExport::current);
    QCOMPARE(contents(path), "trimmed");
    QCOMPARE(contents(QDir(m_trashDir).filePath(QFileInfo(path).fileName())), "mp4");
    QCOMPARE(QDir(m_recordingDir).entryList(QDir::Files).size(), 1);
    QCOMPARE(shownInFolder, QStringList{path});
    QCOMPARE(output::lastRecording(), path);
}

// 比如保存在网络磁盘上。原来的不动，剪好的放在旁边。
void TrimTest::originalIsKeptWithoutTrash()
{
    trashDirectory.clear();
    const QString path = openTrim();
    QStringList saved;
    for (int i = 0; i < 2; ++i) {
        if (i > 0) {
            trim::showTrim(path);
            FakeVideo::open(kDuration);
        }
        dragTime(at(16000), at(23000));
        kept();
        FakeVideoExport::finish();
        QVERIFY(windows().isEmpty());
        saved.append(shownInFolder.last());
        // 关闭的窗口之后才销毁。
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }
    const QString base = QDir(m_recordingDir).filePath(QFileInfo(path).completeBaseName());
    QCOMPARE(saved, (QStringList{base + " 剪辑.mp4", base + " 剪辑 2.mp4"}));
    QCOMPARE(contents(path), "mp4");
    QCOMPARE(contents(saved[0]), "trimmed");
    QCOMPARE(output::lastRecording(), saved[1]);
}

// 在设置里关掉以后，录完和剪完都不打开文件夹，仍然可以剪。
void TrimTest::folderCanStayClosed()
{
    const QString option = "录完后打开文件夹";
    openSettingsPage("录屏");
    QVERIFY(settingsOption(option) && settingsOption(option)->isChecked());
    settingsOption(option)->click();
    openSettingsPage("录屏");
    QVERIFY(!settingsOption(option)->isChecked());

    openTrim();
    const QString path = output::lastRecording();
    QCOMPARE(contents(path), "mp4");
    QCOMPARE(shownInFolder, QStringList());
    dragTime(at(16000), at(23000));
    kept();
    FakeVideoExport::finish();
    QCOMPARE(contents(path), "trimmed");
    QCOMPARE(shownInFolder, QStringList());

    QVERIFY(QFile::remove(path));
    toggleByVoiceOver(settingsOption(option));
    const QString reopened = record();
    QCOMPARE(shownInFolder, QStringList{reopened});
}

void TrimTest::savingCanBeCanceled()
{
    const QString path = openTrim();
    dragTime(at(16000), at(23000));
    kept();
    QTest::mouseClick(button("取消"), Qt::LeftButton);
    QVERIFY(!FakeVideoExport::current);
    QCOMPARE(contents(path), "mp4");
    // 剪好的还在，可以接着剪。
    QCOMPARE(text("kept"), "剪完 00:35");
    QVERIFY(timeline()->isEnabled() && button("保存")->isVisible());
    // 不保存就关掉，原来的不变，也不问。
    kept();
    press(QKeySequence::Close);
    QVERIFY(windows().isEmpty());
    QTRY_VERIFY(!FakeVideoExport::current);
    QCOMPARE(contents(path), "mp4");
    QVERIFY(shownInFolder.isEmpty());
}

// 缩略图读到一半就关掉窗口，退出时不用等它读完。
void TrimTest::closingStopsReading()
{
    FakeVideo::thumbnailsAreSlow = true;
    record(kDuration, "MP4", "完成并剪辑");
    FakeVideo::open(kDuration);
    window()->close();
    // 关闭的窗口之后才销毁。
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(QThreadPool::globalInstance()->waitForDone(1000));
}

void TrimTest::leavingStopsSaving_data()
{
    QTest::addColumn<QString>("item");
    QTest::addColumn<int>("exitCode");
    QTest::newRow("退出") << "退出 Stasis" << 0;
    QTest::newRow("重启") << "重启 Stasis" << Application::kRestartExitCode;
}

// 正在保存时退出或重启，马上停下来，原来的文件不变。
void TrimTest::leavingStopsSaving()
{
    QFETCH(QString, item);
    QFETCH(int, exitCode);
    const QString path = openTrim();
    m_session.reset();
    m_globalShortcuts.unregisterAll();
    const Application application;
    dragTime(at(16000), at(23000));
    kept();
    QVERIFY(FakeVideoExport::current);
    const auto actions = applicationMenu()->actions();
    const auto action = std::ranges::find(actions, item, &QAction::text);
    QVERIFY(action != actions.end());
    QTimer::singleShot(0, *action, &QAction::trigger);
    QCOMPARE(QApplication::exec(), exitCode);
    QVERIFY(windows().isEmpty());
    QVERIFY(!FakeVideoExport::current);
    QCOMPARE(contents(path), "mp4");
}

void TrimTest::failedSavingKeepsEverything()
{
    const QString path = openTrim();
    dragTime(at(16000), at(23000));
    kept();
    QString shown;
    answerDialogs({answerMessage("好", &shown)});
    FakeVideoExport::finish("磁盘满了");
    QCOMPARE(shown, "无法保存录屏\n磁盘满了");
    QCOMPARE(text("kept"), "剪完 00:35");

    // 剪好了，但是放不进文件夹。
    kept();
    const QString target = FakeVideoExport::current->target;
    setWritable(m_recordingDir, false);
    answerDialogs({answerMessage("好", &shown)});
    FakeVideoExport::finish();
    setWritable(m_recordingDir, true);
    QVERIFY2(shown.startsWith("无法保存录屏") && shown.contains(QDir::toNativeSeparators(path)), qPrintable(shown));
    QVERIFY(!QFile::exists(target));
    QCOMPARE(contents(path), "mp4");
    // 重新打开以后还是剪好的样子，回到刚才的画面，可以再存一次。
    FakeVideo::open(kDuration);
    QVERIFY(std::abs(FakeVideo::current->now - 23000) <= 60);
    QVERIFY(isNear(kept(), {{0, 16000}, {23000, kDuration}}));
    FakeVideoExport::finish();
    QCOMPARE(contents(path), "trimmed");
}

void TrimTest::unreadableRecordingIsReported()
{
    record(kDuration, "MP4", "完成并剪辑");
    QString shown;
    answerDialogs({answerMessage("好", &shown)});
    FakeVideo::open(0);
    QVERIFY2(shown.startsWith("无法打开这段录屏"), qPrintable(shown));
    QVERIFY(windows().isEmpty());
}

void TrimTest::recordingIsOpenedOnce()
{
    const QString path = openTrim();
    window()->showMinimized();
    trim::showTrim(path);
    QCOMPARE(windows().size(), 1);
    QVERIFY(!window()->isMinimized());
    const QString other = path + ".mp4";
    QVERIFY(QFile::copy(path, other));
    trim::showTrim(other);
    QCOMPARE(windows().size(), 2);
}

void TrimTest::timelineShowsRecording()
{
    // 没有声音时不留出波形的位置。
    openTrim();
    const int silent = timeline()->height();
    // 第一张是红的，最后一张是蓝的。
    QVERIFY(colorAt(at(1500)).red() > 200 && colorAt(at(1500)).blue() < 50);
    QVERIFY(colorAt(at(38500)).blue() > 200 && colorAt(at(38500)).red() < 80);
    window()->close();

    FakeVideo::levels = QList<float>(Timeline::kLevelCount, 0);
    std::fill(FakeVideo::levels.begin() + 128, FakeVideo::levels.end(), 1.0F);
    openTrim();
    QTRY_VERIFY(timeline()->height() > silent);
    // 后一半响，波形高。
    const auto ink = [](int from, int to) {
        const QImage image = timeline()->grab().toImage();
        const qreal ratio = timeline()->devicePixelRatio();
        const QColor back = image.pixelColor(0, 0);
        int count = 0;
        for (int y = int((kStripY + 32) * ratio); y < int((kStripY + 53) * ratio); ++y) {
            for (int x = int(from * ratio); x < int(to * ratio); ++x)
                count += image.pixelColor(x, y) != back;
        }
        return count;
    };
    QVERIFY(ink(at(24000).x(), at(40000).x()) > 4 * ink(at(2000).x(), at(18000).x()));

    // 剪掉的变淡，窄得写不下字也能恢复。
    const QColor before = colorAt(at(1500));
    dragTime(at(0) - QPoint(6, 0), at(4000));
    QVERIFY(colorAt(at(1500)).green() > before.green() + 100);
    dragTime(at(20000), at(21000));
    timeline()->grab();
    QTest::mouseClick(timeline(), Qt::LeftButton, {}, at(20500));
    QCOMPARE(text("kept"), "剪完 00:38");
    dragTime(at(20000), at(23000));
    timeline()->grab();
    window()->close();

    // 录了一整天，刻度也不会挤在一起。
    openTrim(24 * 3600 * 1000);
    QCOMPARE(text("original"), "原来 24:00:00");
    timeline()->grab();
}

// 没有能剪的录屏时，菜单里没有这一项。
void TrimTest::lastRecordingIsInMenu()
{
    m_session.reset();
    m_globalShortcuts.unregisterAll();
    const Application application;
    QMenu *menu = applicationMenu();
    QVERIFY(menu);
    const auto trimItem = [menu]() -> QAction * {
        // 真实的菜单由系统显示，不用设置层级。
        preparedWindows.insert(menu);
        menu->popup({});
        menu->close();
        for (QAction *action : menu->actions()) {
            if (action->text() == "剪辑上次的录屏…" && action->isVisible())
                return action;
        }
        return nullptr;
    };
    QVERIFY(!trimItem());
    const QString path = record();
    QVERIFY(trimItem());
    trimItem()->trigger();
    QCOMPARE(window()->path(), path);
    QVERIFY(QFile::remove(path));
    QVERIFY(!trimItem());
}

static const bool registered = registerTest<TrimTest>();

#include "TrimTest.moc"
