#pragma once

#include "platform/GlobalHotkey.h"
#include "platform/OutsideClicks.h"
#include "ui/Motion.h"

#include <QPointer>
#include <QRect>
#include <QTimer>
#include <QWidget>

#include <memory>
#include <optional>

class QLabel;
class QScrollArea;
class QToolButton;

namespace stasis {

class ScreenshotArchive;

// 历史横条：屏幕上边的一排历史截图，新的在左边。点一张就复制，横条跟着收起，按 Esc、点别处也收起。
// 按下右上角的图钉以后一直留在屏幕上，点图只复制，可以连续用好几张。
// 用户正在用的程序一直在前台，点完图马上可以粘贴。收起后自动销毁。
class HistoryStrip : public QWidget {
    Q_OBJECT

public:
    // 在鼠标所在的屏幕上打开，已经开着时收起。archive 要比横条活得久。
    static void toggle(ScreenshotArchive &archive);
    // 没有定住时立即收起，不播动画。截屏之前调用，横条不会进到画面里。
    static void closeUnpinned();
    // 立即销毁所有打开中或正在收起的横条。程序退出前调用，避免引用已经销毁的历史记录。
    static void closeAll();

protected:
    // 点了本程序的其他窗口。
    bool eventFilter(QObject *object, QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    class Card;

    HistoryStrip(ScreenshotArchive &archive, const QRect &available);

    // 横条静止时窗口顶部的纵坐标，扣除系统玻璃四周留出的透明边距，让玻璃本身仍贴在固定位置。
    int restTop() const;
    // 用现在的语言写标题和按钮的提示。
    void setTexts();
    // 按现在的历史截图重新排列，横条的宽度跟着变。
    void refresh();
    // 打开时从屏幕顶部滑入并淡入。
    void openAnimated();
    void playOpening();
    // 收起时马上停止交互、还回按键，再向上滑出并淡出。
    void closeAnimated();
    // 按动画的进度移动窗口，改变不透明度。
    void place();
    // 窗口是否可以同时做透明渐变。Windows 带 DWM 毛玻璃的窗口设透明会变灰，只做滑动。
    bool fadesOpacity() const;
    // 没有定住时，按 Esc 和点别处都收起。
    void setPinned(bool pinned);
    // 读出 card 的原图，读不出来时把它从历史截图里去掉。
    QImage read(const Card *card);
    void copy(Card *card);
    void pin(const Card *card);
    void save(const Card *card);
    // 用完了一张图，没有定住时平滑收起。
    void closeIfUnpinned();

    ScreenshotArchive &m_archive;
    // 屏幕上除去菜单栏和程序坞的范围。
    const QRect m_available;
    // 窗口底下有没有系统的玻璃，没有时自己画底色。
    bool m_hasGlass = false;
    // 离最终位置还有多远，现在有多不透明。
    struct Place {
        qreal offset = 0.0;
        qreal opacity = 1.0;
    };
    Place m_place;
    // 开始收起时的位置，没有在收起时为空。
    std::optional<Place> m_closingFrom;
    bool m_awaitingFirstPaint = false;
    QLabel *m_title = nullptr;
    QLabel *m_hint = nullptr;
    QToolButton *m_keepOpen = nullptr;
    QToolButton *m_close = nullptr;
    QScrollArea *m_list = nullptr;
    // 没有历史截图时的说明。
    QLabel *m_empty = nullptr;
    // 最左边一张的时间，没有时为 0。
    qint64 m_newest = 0;
    // 正显示着“已复制”的一张，没有时为空。
    QPointer<Card> m_copied;
    QTimer m_copiedTimer;
    ui::Motion m_motion;
    platform::GlobalHotkey m_escape;
    std::unique_ptr<platform::OutsideClickWatcher> m_outsideClicks;
};

} // namespace stasis
