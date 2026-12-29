#pragma once

#include <QStringList>

class QWidget;

// 检查 window 里现在看得到的文字，包括自己画的，返回每一处问题：
// 画到控件或窗口外面，被省略号代替，一个单词断成两行，和别的文字或按钮重叠，按钮和选项比需要的窄。
// 可以滚动的部分整个都检查，滚动后才看得到的也算。
QStringList textProblems(QWidget *window);
