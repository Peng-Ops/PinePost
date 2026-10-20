#include "window.h"
#include "editor.h"
#include "canvas.h"
#include "theme.h"
#include <QApplication>
#include <QComboBox>
#include <QFontDatabase>
#include <QRawFont>
#include <QPushButton>
#include <QSignalSpy>
#include <QSlider>
#include <QTest>
#include <QTreeWidget>
#include <QLabel>
#include <QHeaderView>
#include <cmath>

namespace {
double luminance(const QColor& color) {
    auto linear = [](double value) { return value <= .04045 ? value / 12.92 : std::pow((value + .055) / 1.055, 2.4); };
    return .2126 * linear(color.redF()) + .7152 * linear(color.greenF()) + .0722 * linear(color.blueF());
}
double contrast(QColor first, QColor second) {
    double a = luminance(first), b = luminance(second);
    return (qMax(a, b) + .05) / (qMin(a, b) + .05);
}
}

class GuiTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        const auto fonts = qEnvironmentVariable("WINDIR", "C:/Windows") + "/Fonts/";
        for (const auto& name : {"msyh.ttc", "msyhbd.ttc", "consola.ttf", "consolab.ttf"})
            QFontDatabase::addApplicationFont(fonts + name);
        auto font = QRawFont::fromFont(QFont("Microsoft YaHei UI", 10));
        QVERIFY(font.isValid()); QVERIFY(font.supportsCharacter(uint(0x4e2d)));
    }
    void darkSystemPaletteKeepsCodeReadable() {
        QPalette dark;
        for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            dark.setColor(group, QPalette::Window, QColor("#202020"));
            dark.setColor(group, QPalette::Base, QColor("#202020"));
            dark.setColor(group, QPalette::Button, QColor("#303030"));
            for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText})
                dark.setColor(group, role, QColor("#f5f5f5"));
        }
        qApp->setPalette(dark);
        applyTheme(*qApp);
        Window window; window.show(); QApplication::processEvents();
        const auto editors = window.findChildren<QPlainTextEdit*>();
        QVERIFY(editors.size() >= 4);
        for (auto* edit : editors) {
            for (auto group : {QPalette::Active, QPalette::Inactive}) {
                auto palette = edit->palette();
                QVERIFY2(contrast(palette.color(group, QPalette::Text), palette.color(group, QPalette::Base)) >= 4.5,
                         "Ordinary code / output must remain readable on the light editor background under a dark system palette");
            }
        }
        auto* label = window.findChild<QLabel*>("brand");
        QVERIFY(label);
        auto* code = window.findChild<CodeEditor*>();
        QVERIFY(code->toPlainText().contains("array.append(value)"));
        auto* languages = window.findChild<QComboBox*>("languageSelector");
        languages->setCurrentIndex(1);
        QVERIFY(code->toPlainText().contains("std::cout"));
        QVERIFY(contrast(code->palette().color(QPalette::Text), code->palette().color(QPalette::Base)) >= 4.5);
        for (auto* selector : window.findChildren<QComboBox*>()) {
            auto palette = selector->palette();
            QVERIFY(contrast(palette.color(QPalette::Text), palette.color(QPalette::Base)) >= 4.5);
        }
        // Also emulate a palette change after startup, rather than only a dark
        // palette at launch. Explicit stylesheet foregrounds must stay readable.
        qApp->setPalette(dark); QApplication::processEvents();
        for (auto* edit : editors) {
            const auto palette = edit->palette();
            QVERIFY(contrast(palette.color(QPalette::Text), palette.color(QPalette::Base)) >= 4.5);
            QVERIFY(contrast(palette.color(QPalette::HighlightedText), palette.color(QPalette::Highlight)) >= 4.5);
        }
        for (auto* labelWidget : window.findChildren<QLabel*>()) if (labelWidget->text().startsWith("代码")) {
            QVERIFY(contrast(labelWidget->palette().color(QPalette::WindowText), QColor("#f6f8fa")) >= 4.5);
        }
        QVERIFY(window.grab().save(QCoreApplication::applicationDirPath() + "/theme-cpp.png"));
        languages->setCurrentIndex(0);
        QVERIFY(window.grab().save(QCoreApplication::applicationDirPath() + "/theme-python.png"));
        applyTheme(*qApp);
    }
    void runSeekPlayAndInvalidate() {
        Window window; window.show();
        auto* runner = window.findChild<Runner*>();
        auto* editor = window.findChild<CodeEditor*>();
        auto* slider = window.findChild<QSlider*>("progressSlider");
        auto* canvas = window.findChild<Canvas*>();
        auto* inspector = window.findChild<QTreeWidget*>("stateInspector");
        auto* run = window.findChild<QPushButton*>("primary");
        auto* play = window.findChild<QPushButton*>("playButton");
        QVERIFY(runner && editor && slider && canvas && run && play);
        QSignalSpy done(runner, &Runner::finished);
        QTest::mouseClick(run, Qt::LeftButton);
        QVERIFY(done.wait(10000)); QVERIFY(done.first()[1].toBool());
        QCOMPARE(slider->maximum(), 22); QCOMPARE(slider->value(), 1);
        slider->setValue(22); QVERIFY(inspector->topLevelItemCount() >= 3);
        QVERIFY(canvas->scene()->items().size() > 20);
        auto finalImage = canvas->grab().toImage(); QVERIFY(!finalImage.isNull());
        slider->setValue(5); slider->setValue(22);
        QCOMPARE(canvas->grab().toImage(), finalImage);
        slider->setValue(1); QTest::mouseClick(play, Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(slider->value() > 1, 3000);
        QTest::mouseClick(play, Qt::LeftButton); QCOMPARE(play->text(), QString("播放"));
        editor->appendPlainText("# modified"); QCOMPARE(slider->maximum(), 0); QVERIFY(!play->isEnabled());
    }
    void treeGraphAndCppThroughWindow() {
        Window window; window.show();
        auto* language = window.findChild<QComboBox*>("languageSelector");
        auto* examples = window.findChild<QComboBox*>("exampleSelector");
        auto* runner = window.findChild<Runner*>();
        auto* slider = window.findChild<QSlider*>("progressSlider");
        auto* run = window.findChild<QPushButton*>("primary");
        auto* editor = window.findChild<CodeEditor*>();
        auto* canvas = window.findChild<Canvas*>();
        for (const auto& scenario : {QString("tree"), QString("graph"), QString("queue"), QString("flow"), QString("stack")}) {
            examples->setCurrentIndex(examples->findData(scenario));
            // A real activated signal is distinct from a programmatic selection.
            QMetaObject::invokeMethod(examples, "activated", Q_ARG(int, examples->currentIndex()));
            QSignalSpy done(runner, &Runner::finished);
            QTest::mouseClick(run, Qt::LeftButton);
            QVERIFY(done.wait(10000)); QVERIFY2(done.first()[1].toBool(), qPrintable(done.first()[2].toString()));
            for (int value = 0; value <= slider->maximum(); ++value) slider->setValue(value);
            QVERIFY(!canvas->grab().isNull());
        }
        language->setCurrentIndex(1);
        QVERIFY(editor->toPlainText().contains("#include"));
        QSignalSpy done(runner, &Runner::finished);
        QTest::mouseClick(run, Qt::LeftButton);
        QVERIFY(done.wait(30000)); QVERIFY(done.first()[1].toBool());
        QCOMPARE(slider->maximum(), 13);
    }
};
QTEST_MAIN(GuiTests)
#include "test_gui.moc"
