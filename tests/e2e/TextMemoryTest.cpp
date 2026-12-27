#include "support/Fixture.h"

// 识别文字用的内存。只放一个用例：之前识别过时，留在程序里的内存会被再次用到，看不出又占了多少。
class TextMemoryTest : public Fixture {
    Q_OBJECT

private slots:
    void textCopyReturnsMemory();
};

// Stasis 一直开着，识别时占用的几百 MB 内存要还给系统，不能留在程序里。
void TextMemoryTest::textCopyReturnsMemory()
{
    openWithSelection(textFrame({{{120, 120}, "OCR 提取文字"}}));
    const int before = usedMemory();
    QCOMPARE(recognizedText(), "OCR 提取文字");
    QCOMPARE_LT(usedMemory() - before, 50);
}

static const bool registered = registerTest<TextMemoryTest>();

#include "TextMemoryTest.moc"
