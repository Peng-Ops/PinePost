#include "window.h"
#include "editor.h"
#include "canvas.h"
#include <QComboBox>
#include <QFontDatabase>
#include <QRawFont>
#include <QPushButton>
#include <QSignalSpy>
#include <QSlider>
#include <QTest>
#include <QTreeWidget>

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
