#pragma once

#include "platform/VideoEditing.h"

#include <QTimer>
#include <QWidget>

#include <atomic>
#include <memory>

class QLabel;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QToolButton;

namespace stasis::trim {

class Cuts;
class Timeline;

// 打开剪辑 path 的窗口，已经开着时切换到它。
void showTrim(const QString &path);

// 剪辑一段录屏：上面是画面，下面是时间轴。保存时覆盖原来的文件，原来的移到废纸篓，然后关闭窗口，打开所在的文件夹。
// 没有保存就关闭时，原来的文件不变。
class TrimWindow : public QWidget {
    Q_OBJECT

public:
    explicit TrimWindow(const QString &path);
    ~TrimWindow() override;

    const QString &path() const { return m_path; }

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QWidget *createControls();
    QWidget *createProgress();
    void openPlayer();
    void showOpened(qint64 duration);
    // 剪掉的部分变了。
    void refresh();
    void setPlaying(bool playing);
    // 播放时跟着更新播放头，跳过剪掉的部分。
    void followPlayer();
    // 停下来，显示 time 时的画面。
    void showFrame(qint64 time);
    void save();
    void setSaving(bool saving);
    // 导出完了，target 是剪好的文件。
    void finishSaving(const QString &target, const QString &error);

    const QString m_path;
    Cuts *m_cuts = nullptr;
    // 显示画面的地方，有自己的原生窗口。
    QWidget *m_view = nullptr;
    Timeline *m_timeline = nullptr;
    QToolButton *m_playButton = nullptr;
    QLabel *m_kept = nullptr;
    QLabel *m_original = nullptr;
    QPushButton *m_saveButton = nullptr;
    // 第一页是平时的按钮，第二页是保存的进度。
    QStackedWidget *m_bottom = nullptr;
    QLabel *m_progressText = nullptr;
    QProgressBar *m_progress = nullptr;
    bool m_isPlaying = false;
    QTimer m_followTimer;
    std::unique_ptr<platform::VideoPlayer> m_player;
    std::unique_ptr<platform::VideoExport> m_export;
    // 后台线程看到它变成 true 就不再读缩略图和声音，否则退出时要等它们读完。
    const std::shared_ptr<std::atomic<bool>> m_isClosed = std::make_shared<std::atomic<bool>>(false);
};

} // namespace stasis::trim
