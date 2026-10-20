#include "window.h"
#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QTimer>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    // The offscreen Qt plugin does not enumerate Windows system fonts itself.
    // Register local fonts for genuine, readable headless QA without bundling them.
    if (QGuiApplication::platformName() == "offscreen") {
        const auto fonts = qEnvironmentVariable("WINDIR", "C:/Windows") + "/Fonts/";
        for (const auto& name : {"msyh.ttc", "msyhbd.ttc", "consola.ttf", "consolab.ttf"})
            QFontDatabase::addApplicationFont(fonts + name);
    }
    app.setApplicationName("AlgoMotion"); app.setOrganizationName("AlgoMotion");
    app.setStyle("Fusion"); app.setFont(QFont("Microsoft YaHei UI", 10));
    app.setStyleSheet(R"(
        QMainWindow { background: #f6f8fa; }
        QLabel#brand { color: #123d4d; font-size: 24px; font-weight: 700; }
        QLabel#muted { color: #718390; }
        QPushButton { padding: 6px 12px; border: 1px solid #d3e0e6; border-radius: 5px; background: white; color: #21404d; }
        QPushButton:hover { background: #e7f2f4; }
        QPushButton:disabled { color: #a6b2b9; background: #f0f3f5; }
        QPushButton#primary { background: #087f8c; color: white; border: 0; }
        QComboBox { padding: 5px; min-width: 90px; }
        QPlainTextEdit, QTreeWidget { border: 1px solid #dce5e9; background: white; selection-background-color: #bce4e7; }
        QSplitter::handle { background: #e5ecef; }
        QStatusBar { color: #647985; }
    )");
    Window window; window.show();
    if (app.arguments().contains("--smoke-test")) {
        QTimer::singleShot(100, &app, [&] { app.exit(window.smokeTest() ? 0 : 1); });
    }
    auto args = app.arguments();
    int capture = args.indexOf("--capture-demo");
    if (capture >= 0 && capture + 1 < args.size()) {
        int example = args.indexOf("--example"), language = args.indexOf("--language");
        QTimer::singleShot(50, &window, [&window, args, capture, example, language] {
            window.captureDemo(args[capture + 1], example >= 0 && example + 1 < args.size() ? args[example + 1] : "linear",
                               language >= 0 && language + 1 < args.size() ? args[language + 1] : "python");
        });
    }
    return app.exec();
}
