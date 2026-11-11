#pragma once
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QStringDecoder>

struct ToolConfig {
    QString python = QString::fromUtf8(AM_DEFAULT_PYTHON);
    QString compiler = QString::fromUtf8(AM_DEFAULT_CXX);
    int compileTimeout = 30000;
    int runTimeout = 10000;
    // Experimental: trace plain Python code with sys.settrace instead of
    // requiring the algomotion SDK. C++ keeps using the SDK for now.
    bool autoTrace = false;
};

class Runner : public QObject {
    Q_OBJECT
public:
    explicit Runner(const QString& projectRoot, QObject* parent = nullptr);
    ~Runner() override;
    bool busy() const { return phase_ != Idle; }
    QString sourcePath() const { return sourcePath_; }
    QString tracePath() const { return tracePath_; }
    void run(const QString& language, const QString& source, const QByteArray& input,
             const ToolConfig& tools);
    void cancel();
signals:
    void output(const QString& text, bool diagnostic);
    void status(const QString& text);
    void finished(const QString& tracePath, bool success, const QString& message);
private:
    enum Phase { Idle, Compiling, Executing } phase_ = Idle;
    QString root_, runDir_, sourcePath_, tracePath_, sdkDir_, language_;
    QString autoTracer_;
    bool auto_ = false;
    QByteArray input_;
    ToolConfig tools_;
    QProcess process_;
    QTimer deadline_, monitor_;
    qint64 outputBytes_ = 0;
    void* job_ = nullptr;
    QString failure_;
    QStringDecoder stdoutDecoder_{QStringDecoder::Utf8}, stderrDecoder_{QStringDecoder::Utf8};
    void launchExecution();
    // <algomotion> records a return address for writes through operator[]
    // (C++ forbids extra parameters on operator[]), so after the program exits
    // we translate those addresses into source lines with addr2line.
    void resolveWriteLines();
    void launch(const QString& executable, const QStringList& args, int timeout);
    void drain();
    void stop(const QString& reason);
    void complete(bool success, const QString& message);
    void killTree();
};
