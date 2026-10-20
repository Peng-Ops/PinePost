#pragma once
#include "model.h"
#include "runner.h"
#include <QMainWindow>
#include <QTimer>
class CodeEditor;
class Canvas;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QTreeWidget;

class Window : public QMainWindow {
    Q_OBJECT
public:
    explicit Window(QWidget* parent = nullptr);
    bool smokeTest();
    void captureDemo(const QString& file, const QString& example, const QString& language);
private:
    QString root_, exampleDir_, currentFile_;
    CodeEditor* editor_;
    Canvas* canvas_;
    Runner* runner_;
    ReplayModel replay_;
    ToolConfig tools_;
    QComboBox *language_, *examples_, *speed_;
    QPlainTextEdit *stdout_, *diagnostics_, *input_;
    QTreeWidget* inspector_;
    QLabel *stepLabel_, *operation_, *status_;
    QPushButton *run_, *cancel_, *play_, *previous_, *next_;
    QSlider* slider_;
    QTimer playback_;
    int index_ = -1;
    bool loading_ = false;
    void loadExample();
    void execute();
    void seek(int index, bool animate);
    void togglePlayback();
    void invalidate();
    void updateControls();
    void updateInspector(const World& world);
    void openCode();
    bool saveCode();
    bool confirmDiscard();
    void configureTools();
    void loadSettings();
    void captureScreenshot();
protected:
    void closeEvent(QCloseEvent* event) override;
};
