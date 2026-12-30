#pragma once

#include "support/Fixture.h"

#include <QLabel>
#include <QLineEdit>
#include <QMenu>

// 每个像素的颜色都不同，一个逻辑像素是 scale 个物理像素。
inline platform::ScreenFrame frameAt(qreal scale, const QRect &geometry = QRect(QPoint(), kScreenSize))
{
    QImage image((QSizeF(geometry.size()) * scale).toSize(), QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x)
            image.setPixel(x, y, qRgb(x % 256, y % 256, (x / 256) * 16 + y / 256));
    }
    image.setDevicePixelRatio(scale);
    image.setColorSpace(QColorSpace::DisplayP3);
    return {geometry, image};
}

inline QPoint endOf(const QRect &rect)
{
    return rect.topLeft() + QPoint(rect.width(), rect.height());
}

inline QString text(const QSize &size)
{
    return QString("%1 × %2").arg(size.width()).arg(size.height());
}

// 在选区的尺寸处输入宽和高、选择比例的操作。
class SizeFixture : public Fixture {
protected:
    template <typename Widget> Widget *visibleChild(const char *name) const
    {
        auto *widget = m_overlay->findChild<Widget *>(name);
        return widget && widget->isVisible() ? widget : nullptr;
    }
    // 可以操作的尺寸，没有显示时为空。
    QWidget *sizeBar() const { return visibleChild<QWidget>("selectionSize"); }
    QLineEdit *widthField() const { return visibleChild<QLineEdit>("selectionWidth"); }
    QLineEdit *heightField() const { return visibleChild<QLineEdit>("selectionHeight"); }
    QToolButton *ratioButton() const { return visibleChild<QToolButton>("selectionRatio"); }
    // 填错时的提示，没有时为空。
    QString hint() const
    {
        const auto *label = visibleChild<QLabel>("selectionHint");
        return label ? label->text() : QString();
    }
    // 输入框里写的尺寸，没有显示时为空。
    QString shownSize() const
    {
        return sizeBar() ? QString("%1 × %2").arg(widthField()->text(), heightField()->text()) : QString();
    }
    static bool isRed(const QLineEdit *field) { return field->property("invalid").toBool(); }

    void openAt(const platform::ScreenFrame &frame, const QRect &selection)
    {
        open({frame});
        // QTest 把 (0, 0) 当成没有给出位置，会按在窗口正中，所以从旁边开始，再把左边拖过去。
        const QPoint corner = selection.topLeft();
        drag(m_overlay, corner.isNull() ? QPoint(1, 0) : corner, endOf(selection));
        if (corner.isNull())
            drag(m_overlay, {1, selection.height() / 2}, {0, selection.height() / 2});
        QCOMPARE(m_overlay->selection(), selection);
        QVERIFY(sizeBar());
        QVERIFY(QTest::qWaitForWindowActive(m_overlay));
    }
    // 点一下 field，输入 number，光标仍然在里面。
    void startTyping(QLineEdit *field, const QString &number) const
    {
        QVERIFY(field);
        // 鼠标移到窗口上时，窗口开始接收按键。
        hover(field->window(), field->mapTo(field->window(), field->rect().center()));
        QVERIFY(QTest::qWaitForWindowActive(field->window()));
        QTest::mouseClick(field, Qt::LeftButton);
        QVERIFY(field->hasFocus());
        // 原来的数字已经选中，直接输入就能换掉。
        QCOMPARE(field->selectedText(), field->text());
        QTest::keyClicks(field, number);
        QCOMPARE(field->text(), number);
    }
    void type(QLineEdit *field, const QString &number) const
    {
        startTyping(field, number);
        QTest::keyClick(field, Qt::Key_Return);
    }
    void typeSize(const QSize &size) const
    {
        type(widthField(), QString::number(size.width()));
        type(heightField(), QString::number(size.height()));
        QCOMPARE(shownSize(), text(size));
    }
    void chooseRatio(const QString &name) const
    {
        QTest::mouseClick(ratioButton(), Qt::LeftButton);
        QMenu *menu = ratioButton()->menu();
        QVERIFY(QTest::qWaitFor([&] { return menu->isVisible(); }));
        const QList<QAction *> actions = menu->actions();
        const auto action = std::ranges::find(actions, name, &QAction::text);
        QVERIFY2(action != actions.end(), qPrintable(name));
        menu->setActiveAction(*action);
        QTest::keyClick(menu, Qt::Key_Return);
        m_overlay->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(m_overlay));
        QCOMPARE(ratioButton()->text(), name);
        QVERIFY((*action)->isChecked());
    }
    // 导出的图片，选区可能由别的屏幕的窗口处理。
    static QImage exportedAnywhere()
    {
        for (const QWidget *window : QApplication::topLevelWidgets()) {
            if (const auto *overlay = qobject_cast<const CaptureOverlay *>(window); overlay && overlay->hasSelection())
                return overlay->selectedImage();
        }
        return {};
    }
    // 截图窗口画出来的画面，没有工具栏这些面板，坐标是缩放比例为 scale 的物理像素。
    QImage shownAt(qreal scale) const
    {
        QImage image((QSizeF(m_overlay->size()) * scale).toSize(), QImage::Format_ARGB32_Premultiplied);
        image.setDevicePixelRatio(scale);
        m_overlay->render(&image, {}, {}, {});
        return image;
    }
};
