#pragma once

#include <QDialog>

// 按键录制对话框：等待用户按下一个键盘键或鼠标键，返回捕获结果。
class CaptureDialog : public QDialog
{
    Q_OBJECT
public:
    struct Result {
        bool valid = false;
        bool isMouse = false;
        int key = 0;         // VK code
        int mouseButton = 0; // 0=左 1=右 2=中
    };

    explicit CaptureDialog(QWidget* parent = nullptr);

    Result result() const;

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    Result m_result;
};
