#pragma once

#include "platform/VideoEditing.h"

#include <QTimer>
#include <QWidget>

#include <atomic>
#include <memory>

class QLabel;
class QProgressBar;
class QPushButton;
class QShortcut;
class QStackedWidget;

namespace stasis::ui {
class DropHint;
}

namespace stasis::trim {

class Cuts;
class PlayButton;
class Timeline;

// 打开剪辑窗口。path 为空时打开空白引导页；已经有同路径或空白窗口时直接复用并切到前台。
void showTrim(const QString &path = {});

// 独立视频剪辑窗口：支持拖入或选择 MP4/MOV/M4V 视频，也可一键打开最近录屏。
// 保存时在原视频旁边生成带时间戳的新 MP4 副本，保留原视频不变，窗口留在屏幕上方便剪出多个版本。
class TrimWindow : public QWidget {
    Q_OBJECT

public:
    explicit TrimWindow(const QString &path = {});
    ~TrimWindow() override;

    const QString &path() const { return m_path; }
    // 打开 path 这段视频，替换当前内容。
    void openFile(const QString &path);

protected:
    bool event(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QWidget *createEmptyPage();
    QWidget *createEditorPage();
    QWidget *createControls();
    QWidget *createProgress();
    void updateLastRecording();
    void chooseFile();
    void showEmpty();
    void showOpened(qint64 duration);
    // 剪掉的部分变了。
    void refresh();
    void setPlaying(bool playing, bool animate = true);
    // 播放时跟着更新播放头，跳过剪掉的部分。
    void followPlayer();
    // 停下来，显示 time 时的画面。
    void showFrame(qint64 time);
    void save();
    void setSaving(bool saving);
    // 导出完了，target 是剪好的临时文件。
    void finishSaving(const QString &target, const QString &error);

    QString m_path;
    Cuts *m_cuts = nullptr;
    // 第一页是空白引导页，第二页是剪辑页。
    QStackedWidget *m_pages = nullptr;
    QWidget *m_emptyPage = nullptr;
    QWidget *m_editorPage = nullptr;
    QWidget *m_controlsArea = nullptr;
    QPushButton *m_openLastButton = nullptr;
    // 显示画面的地方，有自己的原生窗口。
    QWidget *m_view = nullptr;
    Timeline *m_timeline = nullptr;
    PlayButton *m_playButton = nullptr;
    QLabel *m_kept = nullptr;
    QLabel *m_original = nullptr;
    QPushButton *m_saveButton = nullptr;
    QShortcut *m_openShortcut = nullptr;
    // 第一页是平时的按钮，第二页是保存的进度。
    QStackedWidget *m_bottom = nullptr;
    QLabel *m_progressText = nullptr;
    QProgressBar *m_progress = nullptr;
    ui::DropHint *m_dropHint = nullptr;
    bool m_isPlaying = false;
    QTimer m_followTimer;
    QTimer m_doneTimer;
    std::unique_ptr<platform::VideoPlayer> m_player;
    std::unique_ptr<platform::VideoExport> m_export;
    // 每次载入新视频都换一个新的标记，窗口关闭或切换视频时设为 true，后台线程立刻停止读取。
    std::shared_ptr<std::atomic<bool>> m_loadCanceled = std::make_shared<std::atomic<bool>>(false);
};

} // namespace stasis::trim
