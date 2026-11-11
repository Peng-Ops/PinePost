#include "runner.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QSaveFile>
#include <QStringList>
#include <QUuid>
#include <QVector>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

Runner::Runner(const QString& projectRoot, QObject* parent) : QObject(parent), root_(projectRoot) {
    deadline_.setSingleShot(true);
    monitor_.setInterval(50);
    connect(&deadline_, &QTimer::timeout, this, [this] { stop("执行超时，已终止相关进程"); });
    connect(&monitor_, &QTimer::timeout, this, [this] {
        if (QFileInfo(tracePath_).size() > 32 * 1024 * 1024) stop("事件文件超过 32 MiB 上限");
    });
    connect(&process_, &QProcess::readyReadStandardOutput, this, &Runner::drain);
    connect(&process_, &QProcess::readyReadStandardError, this, &Runner::drain);
    connect(&process_, &QProcess::started, this, [this] {
#ifdef Q_OS_WIN
        job_ = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        bool attached = false;
        if (job_ && SetInformationJobObject(HANDLE(job_), JobObjectExtendedLimitInformation, &limits, sizeof(limits))) {
            HANDLE child = OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE, FALSE, DWORD(process_.processId()));
            if (child) { attached = AssignProcessToJobObject(HANDLE(job_), child); CloseHandle(child); }
        }
        if (!attached && job_) { CloseHandle(HANDLE(job_)); job_ = nullptr; }
#endif
        if (phase_ == Executing) { process_.write(input_); process_.closeWriteChannel(); }
    });
    connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) complete(false, "无法启动工具：" + process_.errorString());
    });
    connect(&process_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus exitStatus) {
        drain(); deadline_.stop(); monitor_.stop();
#ifdef Q_OS_WIN
        if (job_) { CloseHandle(HANDLE(job_)); job_ = nullptr; }
#endif
        if (phase_ == Idle) return;
        if (!failure_.isEmpty()) { complete(false, failure_); return; }
        if (exitStatus != QProcess::NormalExit || code != 0) {
            complete(false, QString("%1失败，退出码 %2；可查看已生成的完整事件。")
                .arg(phase_ == Compiling ? "编译" : "运行").arg(code));
        } else if (phase_ == Compiling) launchExecution();
        else {
            if (language_ == "cpp") resolveWriteLines();
            complete(true, "运行完成，可回放事件。");
        }
    });
}

Runner::~Runner() {
    disconnect(&process_, nullptr, this, nullptr);
    if (process_.state() != QProcess::NotRunning) { killTree(); process_.waitForFinished(3000); }
}

void Runner::run(const QString& language, const QString& source, const QByteArray& input, const ToolConfig& tools) {
    if (busy()) return;
    tools_ = tools; language_ = language; input_ = input; outputBytes_ = 0; failure_.clear();
    stdoutDecoder_.resetState(); stderrDecoder_.resetState();
    runDir_ = root_ + "/.runs/" + QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!QDir().mkpath(runDir_)) { emit finished({}, false, "无法创建项目内运行目录"); return; }
    sdkDir_ = QCoreApplication::applicationDirPath() + "/sdk";
    if (!QFileInfo::exists(sdkDir_ + "/cpp/algomotion.hpp")) sdkDir_ = root_ + "/sdk";
    auto_ = tools_.autoTrace && language == "python";
    autoTracer_ = QCoreApplication::applicationDirPath() + "/tools/auto_trace.py";
    if (!QFileInfo::exists(autoTracer_)) autoTracer_ = root_ + "/tools/auto_trace.py";
    if (auto_ && !QFileInfo::exists(autoTracer_)) {
        emit finished({}, false, "自动推断脚本缺失：tools/auto_trace.py");
        return;
    }
    sourcePath_ = runDir_ + (language == "cpp" ? "/program.cpp" : "/program.py");
    tracePath_ = runDir_ + "/trace.jsonl";
    QFile file(sourcePath_);
    if (!file.open(QIODevice::WriteOnly) || file.write(source.toUtf8()) < 0) {
        emit finished({}, false, "无法保存临时代码"); return;
    }
    file.close();
    if (language == "cpp") {
        phase_ = Compiling; emit status("正在编译 C++…");
        launch(tools_.compiler, {"-std=c++17", "-O0", "-g", "-no-pie", "-fno-pie",
            "-finput-charset=UTF-8", "-fexec-charset=UTF-8",
            "-I", sdkDir_ + "/cpp", sourcePath_, "-o", runDir_ + "/program.exe"}, tools_.compileTimeout);
    } else launchExecution();
}

void Runner::launch(const QString& executable, const QStringList& args, int timeout) {
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert("AM_TRACE_PATH", tracePath_);
    environment.insert("AM_MAX_EVENTS", "20000");
    environment.insert("TEMP", QDir::toNativeSeparators(runDir_));
    environment.insert("TMP", QDir::toNativeSeparators(runDir_));
    environment.insert("PYTHONUTF8", "1");
    environment.insert("PYTHONIOENCODING", "utf-8");
    environment.insert("PYTHONDONTWRITEBYTECODE", "1");
    if (!auto_) {
        environment.insert("PYTHONPATH", sdkDir_ + "/python" + QDir::listSeparator() + environment.value("PYTHONPATH"));
    }
    environment.insert("PATH", QFileInfo(tools_.compiler).absolutePath() + QDir::listSeparator() + environment.value("PATH"));
    process_.setProcessEnvironment(environment);
    process_.setWorkingDirectory(runDir_);
    process_.setProgram(executable);
    process_.setArguments(args);
    deadline_.start(qMax(50, timeout)); monitor_.start(); process_.start();
}

void Runner::launchExecution() {
    phase_ = Executing;
    emit status(auto_ ? "正在自动推断结构并记录事件…" : "正在运行并记录事件…");
    if (language_ == "cpp") launch(runDir_ + "/program.exe", {}, tools_.runTimeout);
    else if (auto_) launch(tools_.python, {"-u", autoTracer_, sourcePath_}, tools_.runTimeout);
    else launch(tools_.python, {"-u", sourcePath_}, tools_.runTimeout);
}

void Runner::resolveWriteLines() {
    const QString program = runDir_ + "/program.exe";
    const QString tool = QFileInfo(tools_.compiler).absolutePath() + "/addr2line.exe";
    if (!QFileInfo::exists(program) || !QFileInfo::exists(tool)) return;
    QFile trace(tracePath_);
    if (!trace.open(QIODevice::ReadOnly)) return;
    const auto data = trace.readAll();
    trace.close();

    auto lines = data.split('\n');
    QVector<int> indices;
    QStringList addresses;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].trimmed().isEmpty()) continue;
        const auto event = QJsonDocument::fromJson(lines[i]).object();
        const auto detail = event.value("detail").toObject();
        if (!detail.contains("pc")) continue;
        const qulonglong address = detail.value("pc").toVariant().toULongLong();
        if (!address) continue;
        indices.append(i);
        // addr2line wants the address of the call, not the return address
        addresses.append(QString("0x%1").arg(address - 1, 0, 16));
    }
    if (addresses.isEmpty()) return;

    QProcess process;
    process.start(tool, QStringList{"-a", "-e", program, "-f", "-C", "-i"} + addresses);
    if (!process.waitForStarted(3000)) return;
    if (!process.waitForFinished(15000)) { process.kill(); return; }
    // One section per address, in argument order. With -i each section lists the
    // inline chain from innermost to outermost; the last location is the user's
    // statement, which is what we want.
    const auto output = QString::fromLocal8Bit(process.readAllStandardOutput()).split('\n');
    QStringList locations;
    QString pendingFunction;
    bool inSection = false;
    for (const auto& raw : output) {
        const auto text = raw.trimmed();
        if (text.isEmpty()) continue;
        if (text.startsWith("0x", Qt::CaseInsensitive)) {
            inSection = true;
            pendingFunction.clear();
            locations.append(QString());
            continue;
        }
        if (!inSection) continue;
        if (pendingFunction.isEmpty()) { pendingFunction = text; continue; }
        pendingFunction.clear();
        locations.last() = text;
    }

    int resolved = 0;
    for (int k = 0; k < indices.size() && k < locations.size(); ++k) {
        const auto location = locations[k];
        const int colon = location.lastIndexOf(':');
        if (location.startsWith("??") || colon <= 0) continue;
        bool ok = false;
        const int line = location.mid(colon + 1).toInt(&ok);
        if (!ok || line <= 0) continue;
        auto event = QJsonDocument::fromJson(lines[indices[k]]).object();
        auto source = event.value("source").toObject();
        source.insert("file", location.left(colon));
        source.insert("line", line);
        event.insert("source", source);
        auto detail = event.value("detail").toObject();
        detail.remove("pc");
        event.insert("detail", detail);
        lines[indices[k]] = QJsonDocument(event).toJson(QJsonDocument::Compact);
        ++resolved;
    }
    if (!resolved) return;

    QSaveFile file(tracePath_);
    if (!file.open(QIODevice::WriteOnly)) return;
    for (const auto& line : lines) {
        if (line.trimmed().isEmpty()) continue;
        file.write(line);
        file.write("\n");
    }
    file.commit();
}

void Runner::drain() {
    for (bool diagnostic : {false, true}) {
        QByteArray bytes = diagnostic ? process_.readAllStandardError() : process_.readAllStandardOutput();
        auto left = qMax<qint64>(0, 1024 * 1024 - outputBytes_);
        if (!bytes.isEmpty()) {
            auto accepted = bytes.left(left);
            outputBytes_ += accepted.size();
            if (!accepted.isEmpty()) emit output(diagnostic ? stderrDecoder_(accepted) : stdoutDecoder_(accepted), diagnostic);
            if (bytes.size() > left) stop("文本输出超过 1 MiB 上限");
        }
    }
}

void Runner::killTree() {
#ifdef Q_OS_WIN
    if (job_) { TerminateJobObject(HANDLE(job_), 1); return; }
    if (process_.processId()) QProcess::execute("C:/Windows/System32/taskkill.exe",
        {"/PID", QString::number(process_.processId()), "/T", "/F"});
#endif
    process_.kill();
}
void Runner::stop(const QString& reason) {
    if (!busy() || !failure_.isEmpty()) return;
    failure_ = reason; deadline_.stop(); monitor_.stop();
    if (process_.state() == QProcess::NotRunning) complete(false, reason);
    else killTree();
}
void Runner::cancel() { stop("已取消执行"); }
void Runner::complete(bool success, const QString& message) {
    deadline_.stop(); monitor_.stop(); phase_ = Idle;
    emit status(message); emit finished(tracePath_, success, message);
}
