#include "model.h"
#include "runner.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTest>

class CoreTests : public QObject {
    Q_OBJECT
    QByteArray event(int seq, int value) {
        QJsonObject e{{"version", 1}, {"seq", seq}, {"kind", "watch"}, {"name", "x"}, {"value", value},
                      {"source", QJsonObject{{"line", seq}}}};
        return QJsonDocument(e).toJson(QJsonDocument::Compact) + '\n';
    }
private slots:
    void checkpointsAndBackwardSeek() {
        QByteArray data;
        for (int i = 1; i <= 150; ++i) data += event(i, i);
        ReplayModel model; QString error;
        QVERIFY2(model.loadBytes(data, &error), qPrintable(error));
        for (int i : {149, 63, 0, 128, 12, 64}) QCOMPARE(model.at(i).variables["x"].toInt(), i + 1);
        QVERIFY(model.at(-1).variables.isEmpty());
    }
    void truncatedTraceKeepsPrefix() {
        ReplayModel model; QString error;
        QVERIFY(!model.loadBytes(event(1, 7) + "{\"version\":", &error));
        QCOMPARE(model.count(), 1); QCOMPARE(model.at(0).variables["x"].toInt(), 7);
        QVERIFY(!error.isEmpty());
    }
    void rejectsUnknownVersionAndSequence() {
        ReplayModel model; QString error;
        QVERIFY(!model.loadBytes("{\"version\":2,\"seq\":1}\n", &error));
        QCOMPARE(model.count(), 0);
        QVERIFY(!model.loadBytes(event(2, 1), &error));
    }
    void rejectsDanglingEdge() {
        QJsonObject state{{"id", "s1"}, {"type", "graph"}, {"nodes", QJsonArray{}},
            {"edges", QJsonArray{QJsonObject{{"from", "n1"}, {"to", "n2"}}}}};
        QJsonObject e{{"version", 1}, {"seq", 1}, {"kind", "structure"}, {"structure", "s1"}, {"state", state}};
        ReplayModel model; QString error;
        QVERIFY(!model.loadBytes(QJsonDocument(e).toJson(QJsonDocument::Compact), &error));
    }
    void pythonExecutionAndStdin() {
        Runner runner(QString::fromUtf8(AM_SOURCE_ROOT)); ToolConfig tools;
        QSignalSpy done(&runner, &Runner::finished), outputs(&runner, &Runner::output);
        runner.run("python", "import algomotion as am\na = am.SeqList('A')\na.append(int(input()))\nprint('ok')\n", "42\n", tools);
        QVERIFY(done.wait(10000)); QVERIFY(done.first()[1].toBool());
        ReplayModel model; QString error; QVERIFY(model.load(done.first()[0].toString(), &error));
        QCOMPARE(model.count(), 2);
        QCOMPARE(model.at(1).structures["s1"].value("nodes").toArray().first().toObject().value("value").toInt(), 42);
        QVERIFY(!outputs.isEmpty());
    }
    void cppCompilationAndRun() {
        Runner runner(QString::fromUtf8(AM_SOURCE_ROOT)); ToolConfig tools;
        QSignalSpy done(&runner, &Runner::finished);
        runner.run("cpp", "#include \"algomotion.hpp\"\nint main(){ am::Stack s = AM_STEP(am::Stack(\"S\")); AM_STEP(s.push(9)); }", {}, tools);
        QVERIFY(done.wait(30000)); QVERIFY(done.first()[1].toBool());
        ReplayModel model; QString error; QVERIFY2(model.load(done.first()[0].toString(), &error), qPrintable(error));
        QCOMPARE(model.count(), 2);
    }
    void compilerError() {
        Runner runner(QString::fromUtf8(AM_SOURCE_ROOT)); ToolConfig tools;
        QSignalSpy done(&runner, &Runner::finished);
        runner.run("cpp", "int main( {", {}, tools);
        QVERIFY(done.wait(30000)); QVERIFY(!done.first()[1].toBool()); QVERIFY(!runner.busy());
    }
    void runtimeExceptionKeepsTrace() {
        Runner runner(QString::fromUtf8(AM_SOURCE_ROOT)); ToolConfig tools;
        QSignalSpy done(&runner, &Runner::finished);
        runner.run("python", "import algomotion as am\ns = am.Stack()\ns.push(1)\nraise ValueError('expected')", {}, tools);
        QVERIFY(done.wait(10000)); QVERIFY(!done.first()[1].toBool());
        ReplayModel model; QString error; QVERIFY(model.load(done.first()[0].toString(), &error)); QCOMPARE(model.count(), 2);
    }
    void timeoutAndCancel() {
        Runner runner(QString::fromUtf8(AM_SOURCE_ROOT)); ToolConfig tools; tools.runTimeout = 150;
        QSignalSpy done(&runner, &Runner::finished);
        runner.run("python", "while True: pass", {}, tools);
        QVERIFY(done.wait(5000)); QVERIFY(!done.first()[1].toBool()); QVERIFY(!runner.busy());
        done.clear(); tools.runTimeout = 10000;
        runner.run("python", "import time; time.sleep(20)", {}, tools);
        QTimer::singleShot(100, &runner, &Runner::cancel);
        QVERIFY(done.wait(5000)); QVERIFY(!done.first()[1].toBool()); QVERIFY(!runner.busy());
    }
    void missingTool() {
        Runner runner(QString::fromUtf8(AM_SOURCE_ROOT)); ToolConfig tools; tools.python = "Z:/missing/python.exe";
        QSignalSpy done(&runner, &Runner::finished);
        runner.run("python", "pass", {}, tools);
        if (done.isEmpty()) QVERIFY(done.wait(3000));
        QVERIFY(!done.first()[1].toBool()); QVERIFY(!runner.busy());
    }
    void outputLimit() {
        Runner runner(QString::fromUtf8(AM_SOURCE_ROOT)); ToolConfig tools;
        QSignalSpy done(&runner, &Runner::finished);
        runner.run("python", "print('x' * (2 * 1024 * 1024))", {}, tools);
        QVERIFY(done.wait(5000)); QVERIFY(!done.first()[1].toBool());
    }
};
QTEST_MAIN(CoreTests)
#include "test_core.moc"
