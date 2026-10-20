#pragma once
#include <QPlainTextEdit>
#include <QSyntaxHighlighter>

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT
public:
    explicit CodeEditor(QWidget* parent = nullptr);
    int gutterWidth() const;
    void paintGutter(QPaintEvent* event);
    void setExecutionLine(int line);
    void setLanguage(const QString& language);
protected:
    void resizeEvent(QResizeEvent* event) override;
private:
    QWidget* gutter_;
    QSyntaxHighlighter* highlighter_;
    int executionLine_ = 0;
};
