#include "support/Fixture.h"

// 识别文字用的内存。
class TextMemoryTest : public Fixture {
    Q_OBJECT

private slots:
    // 要最先运行：之前识别过时，留在程序里的内存会被再次用到，看不出又占了多少。
    void textCopyReturnsMemory();
    void wholeScreenTextCopyNeedsLimitedMemory();
};

// Stasis 一直开着，识别时占用的几百 MB 内存要还给系统，不能留在程序里。
void TextMemoryTest::textCopyReturnsMemory()
{
    openWithSelection(textFrame({{{120, 120}, "OCR 提取文字"}}));
    const int before = usedMemory();
    QCOMPARE(recognizedText(), "OCR 提取文字");
    QCOMPARE_LT(usedMemory() - before, 50);
}

// 图片很大时分段识别，占用的内存不能跟着图片一直变大。这张比 5K 屏幕还大一些。
void TextMemoryTest::wholeScreenTextCopyNeedsLimitedMemory()
{
    platform::ScreenFrame frame = textFrame({{{120, 120}, "OCR 提取文字"}});
    frame.image = frame.image.scaled(frame.image.size() * 3);
    frame.image.setDevicePixelRatio(kScale * 3);
    open({frame});
    QTest::mouseClick(m_overlay, Qt::LeftButton, {}, {400, 300});
    QCOMPARE(recognizedText(), "OCR 提取文字");
    QCOMPARE_LT(peakRecognitionMemory(), 1400);
}

static const bool registered = registerTest<TextMemoryTest>();

#include "TextMemoryTest.moc"
