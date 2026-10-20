#include "window.h"
#include "theme.h"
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
    applyTheme(app);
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
