#include "trim/TrimWindow.h"

#include "output/RecordingOutput.h"
#include "output/SaveDialog.h"
#include "platform/Windowing.h"
#include "trim/Cuts.h"
#include "trim/Timeline.h"
#include "ui/Alerts.h"
#include "ui/Icon.h"
#include "ui/Panel.h"
#include "ui/ShortcutField.h"
#include "ui/TimeText.h"

#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScreen>
#include <QShortcut>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtConcurrentRun>

#include <algorithm>
#include <chrono>
#include <utility>

namespace stasis::trim {

using namespace std::chrono_literals;

namespace {

constexpr QSize kSize(1100, 720);
constexpr QSize kMinSize(640, 440);
// 窗口的标题栏，和窗口与屏幕边缘之间至少留的空隙。
constexpr int kScreenMargin = 60;
constexpr int kMargin = 36;
constexpr int kBottomHeight = 34;
constexpr int kSaveWidth = 90;
// 画面四周的底色比窗口深一些，看得出画面到哪里为止。
constexpr int kBackdropDarkness = 112;
constexpr auto kFollowInterval = 16ms;
// 按一次方向键移动一帧，录屏每秒 30 帧，单位是毫秒。
constexpr qint64 kFrameTime = 33;

// 四舍五入到秒。鼠标拖出的位置有零头，舍去时剪掉 7 秒看起来像剪掉了 8 秒。
QString roundedText(qint64 time)
{
    return ui::timeText(time + 500);
}

QString saveHint()
{
#ifdef Q_OS_WIN
    return TrimWindow::tr("trim.save.hint.windows");
#else
    return TrimWindow::tr("trim.save.hint.macos");
#endif
}

// 时间轴上显示的内容，在后台线程里读。
struct Overview {
    QList<QImage> thumbnails;
    QList<float> levels;
};

} // namespace

void showTrim(const QString &path)
{
    for (QWidget *window : QApplication::topLevelWidgets()) {
        if (auto *opened = qobject_cast<TrimWindow *>(window); opened && opened->path() == path) {
            opened->setWindowState(opened->windowState() & ~Qt::WindowMinimized);
            platform::showInFront(opened);
            return;
        }
    }
    platform::showInFront(new TrimWindow(path));
}

TrimWindow::TrimWindow(const QString &path)
    : m_path(path)
    , m_cuts(new Cuts(this))
    , m_view(new QWidget(this))
    , m_timeline(new Timeline(m_cuts, this))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(tr("trim.title").arg(QFileInfo(path).fileName()));

    // 只有它需要原生窗口，其他控件仍然画在一起。
    m_view->setAttribute(Qt::WA_DontCreateNativeAncestors);
    m_view->setAttribute(Qt::WA_NativeWindow);
    m_view->setAutoFillBackground(true);
    QPalette backdrop = m_view->palette();
    backdrop.setColor(QPalette::Window, backdrop.color(QPalette::Window).darker(kBackdropDarkness));
    m_view->setPalette(backdrop);

    m_bottom = new QStackedWidget(this);
    m_bottom->setFixedHeight(kBottomHeight);
    m_bottom->addWidget(createControls());
    m_bottom->addWidget(createProgress());

    auto *bottomLayout = new QVBoxLayout;
    bottomLayout->setContentsMargins(kMargin - Timeline::kInset, 8, kMargin - Timeline::kInset, 12);
    bottomLayout->setSpacing(12);
    bottomLayout->addWidget(m_timeline);
    bottomLayout->addWidget(m_bottom);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_view, 1);
    layout->addLayout(bottomLayout);
    setMinimumSize(kMinSize);
    resize(kSize.boundedTo(screen()->availableGeometry().size() - QSize(kScreenMargin, kScreenMargin)));

    new QShortcut(QKeySequence::Close, this, this, &QWidget::close);
    // 时间轴不能用时，这些快捷键也没有作用。
    new QShortcut(QKeySequence::Undo, m_timeline, m_cuts, &Cuts::undo);
    new QShortcut(QKeySequence::Redo, m_timeline, m_cuts, &Cuts::redo);
    new QShortcut(Qt::Key_Space, m_timeline, this, [this] { setPlaying(!m_isPlaying); });
    for (const auto &[key, step] : {std::pair(Qt::Key_Left, -kFrameTime), std::pair(Qt::Key_Right, kFrameTime)})
        new QShortcut(key, m_timeline, this, [this, step] { showFrame(m_timeline->position() + step); });

    connect(m_cuts, &Cuts::changed, this, &TrimWindow::refresh);
    connect(m_timeline, &Timeline::positionPicked, this, &TrimWindow::showFrame);
    m_followTimer.setInterval(kFollowInterval);
    m_followTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_followTimer, &QTimer::timeout, this, &TrimWindow::followPlayer);

    // 打开以后才能剪。
    m_timeline->setEnabled(false);
    m_bottom->setEnabled(false);
    setPlaying(false);
    openPlayer();
}

TrimWindow::~TrimWindow()
{
    *m_isClosed = true;
}

QWidget *TrimWindow::createControls()
{
    auto *controls = new QWidget(this);
    m_playButton = ui::createPanelButton(controls);
    m_playButton->setAccessibleName(tr("trim.play"));
    connect(m_playButton, &QToolButton::clicked, this, [this] { setPlaying(!m_isPlaying); });
    m_kept = new QLabel(controls);
    m_kept->setObjectName(QStringLiteral("kept"));
    m_original = new QLabel(controls);
    m_original->setObjectName(QStringLiteral("original"));
    m_original->setForegroundRole(QPalette::PlaceholderText);
    m_saveButton = ui::createAlignedButton<QPushButton>(tr("trim.save"), controls);
    m_saveButton->setMinimumWidth(kSaveWidth);
    m_saveButton->setDefault(true);
    m_saveButton->setToolTip(saveHint() + u'\t' + ui::shortcutText(QKeySequence::Save));
    connect(m_saveButton, &QPushButton::clicked, this, &TrimWindow::save);
    new QShortcut(QKeySequence::Save, this, m_saveButton, &QPushButton::click);

    auto *layout = new QHBoxLayout(controls);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);
    layout->addWidget(m_playButton);
    layout->addWidget(m_kept);
    layout->addWidget(m_original);
    layout->addStretch();
    layout->addWidget(m_saveButton);
    return controls;
}

QWidget *TrimWindow::createProgress()
{
    auto *page = new QWidget(this);
    m_progressText = new QLabel(page);
    m_progressText->setObjectName(QStringLiteral("progress"));
    m_progress = new QProgressBar(page);
    m_progress->setTextVisible(false);
    auto *cancelButton = ui::createAlignedButton<QPushButton>(tr("alert.cancel"), page);
    cancelButton->setMinimumWidth(kSaveWidth);
    connect(cancelButton, &QPushButton::clicked, this, [this] {
        m_export.reset();
        setSaving(false);
    });

    auto *layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);
    layout->addWidget(m_progressText);
    layout->addWidget(m_progress, 1);
    layout->addWidget(cancelButton);
    return page;
}

void TrimWindow::openPlayer()
{
    m_player = platform::openVideo(m_path, m_view, [this](qint64 duration) { showOpened(duration); });
}

void TrimWindow::showOpened(qint64 duration)
{
    if (duration == 0) {
        ui::showWarning(tr("trim.unreadable"), tr("trim.unreadable.detail"));
        close();
        return;
    }
    // 没有存成、重新打开时，已经剪好的还在。
    if (m_cuts->duration() > 0) {
        showFrame(m_timeline->position());
        return;
    }
    m_cuts->setDuration(duration);
    m_original->setText(tr("trim.original").arg(roundedText(duration)));
    m_timeline->setEnabled(true);
    m_bottom->setEnabled(true);
    QtConcurrent::run([path = m_path, duration, size = m_timeline->thumbnailSize(), isClosed = m_isClosed] {
        return Overview{platform::videoThumbnails(path, duration, Timeline::kThumbnailCount, size, *isClosed),
                        platform::soundLevels(path, Timeline::kLevelCount, *isClosed)};
    }).then(this, [this](const Overview &overview) {
        m_timeline->setThumbnails(overview.thumbnails);
        m_timeline->setSoundLevels(overview.levels);
    });
}

void TrimWindow::closeEvent(QCloseEvent *event)
{
    QWidget::closeEvent(event);
    platform::leaveFront();
}

void TrimWindow::refresh()
{
    m_kept->setText(tr("trim.kept").arg(roundedText(m_cuts->keptDuration())));
    m_saveButton->setEnabled(!m_cuts->removed().isEmpty());
}

void TrimWindow::setPlaying(bool playing)
{
    m_isPlaying = playing;
    m_playButton->setIcon(
        ui::createIcon(playing ? QStringLiteral(":/icons/pause.svg") : QStringLiteral(":/icons/start.svg")));
    if (!playing) {
        m_followTimer.stop();
        if (m_player)
            m_player->setPlaying(false);
        return;
    }
    // 已经放完了，从头开始。
    if (m_timeline->position() >= m_cuts->end() - kFrameTime || m_timeline->position() < m_cuts->start())
        m_player->seek(m_cuts->start());
    m_player->setPlaying(true);
    m_followTimer.start();
}

void TrimWindow::followPlayer()
{
    const qint64 position = m_player->position();
    if (position >= m_cuts->end()) {
        showFrame(m_cuts->end());
        return;
    }
    const auto isInside = [position](const TimeRange &range) {
        return position >= range.start && position < range.end;
    };
    const Ranges &removed = m_cuts->removed();
    if (const auto cut = std::ranges::find_if(removed, isInside); cut != removed.end())
        m_player->seek(cut->end);
    m_timeline->setPosition(m_player->position());
}

void TrimWindow::showFrame(qint64 time)
{
    setPlaying(false);
    const qint64 position = std::clamp(time, m_cuts->start(), m_cuts->end());
    m_timeline->setPosition(position);
    m_player->seek(position);
}

void TrimWindow::save()
{
    setPlaying(false);
    setSaving(true);
    const QString target = output::newRecordingPath(QFileInfo(m_path).suffix());
    const auto showProgress = [this](int percent) {
        m_progress->setValue(percent);
        m_progressText->setText(tr("trim.saving").arg(percent));
    };
    showProgress(0);
    m_export = platform::exportVideo(m_path, target, m_cuts->kept(), showProgress,
                                     [this, target](const QString &error) { finishSaving(target, error); });
}

void TrimWindow::setSaving(bool saving)
{
    m_bottom->setCurrentIndex(saving ? 1 : 0);
    m_timeline->setEnabled(!saving);
}

void TrimWindow::finishSaving(const QString &target, const QString &error)
{
    m_export.reset();
    QString saved;
    if (error.isEmpty()) {
        // Windows 上开着的文件不能移动。
        m_player.reset();
        saved = output::replaceRecording(m_path, target);
    }
    if (!saved.isEmpty()) {
        close();
        output::revealRecording(saved);
        return;
    }
    setSaving(false);
    if (error.isEmpty()) {
        openPlayer();
        output::showSaveError(tr("save.recording.failed"), m_path);
    } else {
        ui::showWarning(tr("save.recording.failed"), error);
    }
}

} // namespace stasis::trim
