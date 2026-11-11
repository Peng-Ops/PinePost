#include "window.h"
#include "canvas.h"
#include "editor.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

Window::Window(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("AlgoMotion · 让数据结构动起来"); resize(1480, 920);
    root_ = QString::fromUtf8(AM_SOURCE_ROOT);
    if (!QFileInfo::exists(root_ + "/CMakeLists.txt")) root_ = QCoreApplication::applicationDirPath();
    exampleDir_ = QCoreApplication::applicationDirPath() + "/examples";
    if (!QFileInfo::exists(exampleDir_)) exampleDir_ = root_ + "/examples";
    loadSettings(); runner_ = new Runner(root_, this);

    auto* central = new QWidget; auto* outer = new QVBoxLayout(central); outer->setContentsMargins(16, 10, 16, 12);
    auto* heading = new QHBoxLayout;
    auto* title = new QLabel("AlgoMotion"); title->setObjectName("brand"); heading->addWidget(title);
    auto* subtitle = new QLabel("本地执行 / 结构事件 / 可逆回放"); subtitle->setObjectName("muted"); heading->addWidget(subtitle); heading->addStretch();
    language_ = new QComboBox; language_->addItem("Python", "python"); language_->addItem("C++17", "cpp"); heading->addWidget(language_);
    language_->setObjectName("languageSelector");
    examples_ = new QComboBox;
    examples_->setObjectName("exampleSelector");
    examples_->addItem("顺序表与链表", "linear"); examples_->addItem("栈：后进先出", "stack");
    examples_->addItem("队列：循环与回绕", "queue"); examples_->addItem("二叉树：连接与删除", "tree");
    examples_->addItem("图：节点与边", "graph"); examples_->addItem("多结构数据流", "flow");
    examples_->addItem("STL 容器（仅 C++）", "stl/containers");
    examples_->addItem("自动推断示例（无 SDK）", "auto/plain"); heading->addWidget(examples_);
    run_ = new QPushButton("运行  F5"); run_->setObjectName("primary"); cancel_ = new QPushButton("取消");
    heading->addWidget(run_); heading->addWidget(cancel_); outer->addLayout(heading);

    auto* horizontal = new QSplitter;
    editor_ = new CodeEditor; editor_->setObjectName("codeEditor");
    auto* editorBox = new QWidget; auto* editLayout = new QVBoxLayout(editorBox); editLayout->setContentsMargins(0, 0, 0, 0);
    editLayout->addWidget(new QLabel("代码  ·  Python 自动定位 / C++ 用 AM_STEP 标记")); editLayout->addWidget(editor_);
    horizontal->addWidget(editorBox);
    canvas_ = new Canvas; canvas_->setObjectName("structureCanvas"); horizontal->addWidget(canvas_);
    inspector_ = new QTreeWidget; inspector_->setHeaderLabels({"状态 / 变量", "值"}); inspector_->setColumnWidth(0, 125); inspector_->setMinimumWidth(220);
    inspector_->setObjectName("stateInspector");
    horizontal->addWidget(inspector_); horizontal->setSizes({450, 760, 240}); horizontal->setStretchFactor(1, 1);

    auto* tabs = new QTabWidget;
    stdout_ = new QPlainTextEdit; stdout_->setReadOnly(true); stdout_->setPlaceholderText("用户程序的标准输出");
    diagnostics_ = new QPlainTextEdit; diagnostics_->setReadOnly(true); diagnostics_->setPlaceholderText("编译器诊断、异常及运行状态");
    input_ = new QPlainTextEdit; input_->setPlaceholderText("运行前填写标准输入；发送后关闭输入流，不支持运行中交互输入。");
    tabs->addTab(stdout_, "标准输出"); tabs->addTab(diagnostics_, "诊断与状态"); tabs->addTab(input_, "标准输入");
    auto* vertical = new QSplitter(Qt::Vertical); vertical->addWidget(horizontal); vertical->addWidget(tabs); vertical->setSizes({650, 130});
    outer->addWidget(vertical, 1);
    operation_ = new QLabel("选择示例并运行，查看真实执行产生的结构事件。"); operation_->setWordWrap(true); outer->addWidget(operation_);
    auto* controls = new QHBoxLayout;
    previous_ = new QPushButton("← 上一步"); play_ = new QPushButton("播放"); next_ = new QPushButton("下一步 →");
    controls->addWidget(previous_); controls->addWidget(play_); controls->addWidget(next_);
    slider_ = new QSlider(Qt::Horizontal); slider_->setRange(0, 0); controls->addWidget(slider_, 1);
    slider_->setObjectName("progressSlider"); play_->setObjectName("playButton");
    stepLabel_ = new QLabel("0 / 0"); controls->addWidget(stepLabel_);
    speed_ = new QComboBox; for (double value : {.5, 1., 2., 4.}) speed_->addItem(QString::number(value) + "×", value);
    speed_->setCurrentIndex(1); controls->addWidget(speed_);
    auto* fit = new QPushButton("适应画布"); controls->addWidget(fit); outer->addLayout(controls); setCentralWidget(central);
    status_ = new QLabel("就绪 · 本地代码工具；不是安全沙箱"); statusBar()->addWidget(status_, 1);

    auto* fileMenu = menuBar()->addMenu("文件");
    auto* open = fileMenu->addAction("打开代码…"); open->setShortcut(QKeySequence::Open); connect(open, &QAction::triggered, this, &Window::openCode);
    auto* save = fileMenu->addAction("保存代码…"); save->setShortcut(QKeySequence::Save); connect(save, &QAction::triggered, this, [this] { saveCode(); });
    auto* image = fileMenu->addAction("保存结构图 PNG…"); connect(image, &QAction::triggered, this, &Window::captureScreenshot);
    auto* trace = fileMenu->addAction("保存事件 JSONL…"); connect(trace, &QAction::triggered, this, [this] {
        if (runner_->busy() || !replay_.count() || !QFileInfo::exists(runner_->tracePath())) return;
        auto path = QFileDialog::getSaveFileName(this, "保存事件", root_ + "/events.jsonl", "JSONL (*.jsonl)");
        if (!path.isEmpty()) {
            if (QFileInfo(path).absoluteFilePath() == QFileInfo(runner_->tracePath()).absoluteFilePath()) return;
            QFile source(runner_->tracePath());
            QFile target(path);
            if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly) || target.write(source.readAll()) < 0)
                QMessageBox::warning(this, "保存失败", "无法写入目标文件");
        }
    });
    auto* settings = menuBar()->addAction("工具设置…"); connect(settings, &QAction::triggered, this, &Window::configureTools);
    auto* about = menuBar()->addAction("使用说明"); connect(about, &QAction::triggered, this, [this] {
        QMessageBox::information(this, "AlgoMotion", "1. 选择语言和示例，或打开代码。\n2. 使用 algomotion 容器；C++ 操作用 AM_STEP 包裹。\n3. 运行后回放，黄色为当前操作，绿色为访问过的节点。\n4. 修改代码会清空旧回放，避免代码位置与结果不一致。\n\n结构值为 32 位整数，索引从 0 开始。每结构最多 128 节点，每次最多 16 个结构。\n滚轮缩放，拖动画布平移。完整接口与限制见 README。\n执行的是本地真实代码，请只运行自己信任的程序。");
    });
    auto* runAction = new QAction(this); runAction->setShortcut(Qt::Key_F5); addAction(runAction); connect(runAction, &QAction::triggered, this, &Window::execute);
    connect(run_, &QPushButton::clicked, this, &Window::execute);
    connect(cancel_, &QPushButton::clicked, runner_, &Runner::cancel);
    connect(previous_, &QPushButton::clicked, this, [this] { playback_.stop(); seek(index_ - 1, true); });
    connect(next_, &QPushButton::clicked, this, [this] { playback_.stop(); seek(index_ + 1, true); });
    connect(play_, &QPushButton::clicked, this, &Window::togglePlayback);
    connect(fit, &QPushButton::clicked, canvas_, &Canvas::fitContent);
    connect(slider_, &QSlider::valueChanged, this, [this](int value) { playback_.stop(); seek(value - 1, false); });
    connect(speed_, &QComboBox::currentIndexChanged, this, [this] { playback_.setInterval(int(750 / speed_->currentData().toDouble())); });
    playback_.setInterval(750);
    connect(&playback_, &QTimer::timeout, this, [this] {
        if (index_ + 1 >= replay_.count()) { playback_.stop(); updateControls(); }
        else seek(index_ + 1, true);
    });
    connect(editor_, &QPlainTextEdit::textChanged, this, [this] { if (!loading_) invalidate(); });
    connect(language_, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (!confirmDiscard()) { QSignalBlocker block(language_); language_->setCurrentIndex(index == 0 ? 1 : 0); return; }
        loadExample();
    });
    connect(examples_, &QComboBox::activated, this, [this] { if (confirmDiscard()) loadExample(); });
    connect(runner_, &Runner::status, status_, &QLabel::setText);
    connect(runner_, &Runner::output, this, [this](const QString& message, bool diagnostic) {
        auto* output = diagnostic ? diagnostics_ : stdout_;
        auto cursor = output->textCursor(); cursor.movePosition(QTextCursor::End); cursor.insertText(message); output->setTextCursor(cursor);
    });
    connect(runner_, &Runner::finished, this, [this, tabs](const QString& path, bool success, const QString& message) {
        editor_->setReadOnly(false); language_->setEnabled(true); examples_->setEnabled(true); input_->setReadOnly(false);
        QString error;
        if (!path.isEmpty()) replay_.load(path, &error);
        diagnostics_->appendPlainText(message);
        if (!error.isEmpty()) diagnostics_->appendPlainText(error);
        if (!success || !error.isEmpty()) tabs->setCurrentIndex(1);
        else tabs->setCurrentIndex(0);
        slider_->setRange(0, replay_.count()); seek(replay_.count() ? 0 : -1, false);
        updateControls();
    });
    loadExample(); updateControls();
}

bool Window::confirmDiscard() {
    if (runner_->busy()) return false;
    if (!editor_->document()->isModified()) return true;
    auto answer = QMessageBox::question(this, "代码尚未保存", "是否保存当前代码？", QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    return answer == QMessageBox::Discard || (answer == QMessageBox::Save && saveCode());
}
void Window::loadExample() {
    auto language = language_->currentData().toString();
    const auto example = examples_->currentData().toString();
    // Some examples exist for one language only; say so instead of failing to
    // open a file that was never there.
    if (language != "cpp" && example.startsWith("stl/")) {
        status_->setText("该示例只提供 C++ 版本：请先切换到 C++17。");
        return;
    }
    if (language == "cpp" && example.startsWith("auto/")) {
        status_->setText("该示例只提供 Python 版本：自动推断模式下运行。");
        return;
    }
    QFile file(exampleDir_ + "/" + example + (language == "cpp" ? ".cpp" : ".py"));
    if (!file.open(QIODevice::ReadOnly)) { status_->setText("示例文件未找到：" + file.fileName()); return; }
    loading_ = true; editor_->setLanguage(language); editor_->setPlainText(QString::fromUtf8(file.readAll()));
    editor_->document()->setModified(false); currentFile_.clear(); loading_ = false; invalidate();
}
void Window::invalidate() {
    playback_.stop(); replay_.clear(); index_ = -1; editor_->setExecutionLine(0);
    { QSignalBlocker block(slider_); slider_->setRange(0, 0); }
    canvas_->showWorld({}, false); inspector_->clear(); operation_->setText("运行当前代码后生成新回放。"); updateControls();
}
void Window::execute() {
    if (runner_->busy()) return;
    invalidate(); stdout_->clear(); diagnostics_->clear();
    editor_->setReadOnly(true); language_->setEnabled(false); examples_->setEnabled(false); input_->setReadOnly(true);
    runner_->run(language_->currentData().toString(), editor_->toPlainText(), input_->toPlainText().toUtf8(), tools_);
    updateControls();
}
void Window::seek(int index, bool animate) {
    index_ = qBound(-1, index, replay_.count() - 1);
    auto world = replay_.at(index_); auto event = world.event;
    canvas_->showWorld(world, animate, int(280 / speed_->currentData().toDouble()));
    editor_->setExecutionLine(event.value("source").toObject().value("line").toInt());
    { QSignalBlocker block(slider_); slider_->setValue(index_ + 1); }
    QString op = event.value("kind") == "watch" ? "watch" : event.value("op").toString();
    QString detail;
    if (event.value("kind") == "watch") detail = event.value("name").toString();
    else {
        auto info = event.value("detail").toObject();
        if (info.contains("moved")) detail += QString(" · 搬移 %1 个已有元素").arg(info.value("moved").toInt());
        if (info.contains("traversed")) detail += QString(" · 按索引定位 %1").arg(info.value("traversed").toInt());
        if (info.contains("old_capacity")) {
            int oldCapacity = info.value("old_capacity").toInt();
            int capacity = event.value("state").toObject().value("capacity").toInt();
            if (oldCapacity != capacity) detail += QString(" · 扩容 %1 → %2").arg(oldCapacity).arg(capacity);
        }
    }
    operation_->setText(index_ < 0 ? "初始状态 · 尚未应用任何事件。" : QString("#%1  %2  %3%4").arg(index_ + 1).arg(operationText(op), event.value("structure").toString(), detail));
    updateInspector(world); updateControls();
}
void Window::updateControls() {
    bool busy = runner_ && runner_->busy();
    run_->setEnabled(!busy); cancel_->setEnabled(busy);
    previous_->setEnabled(!busy && index_ >= 0); next_->setEnabled(!busy && index_ + 1 < replay_.count());
    play_->setEnabled(!busy && replay_.count() > 0); slider_->setEnabled(!busy && replay_.count() > 0);
    play_->setText(playback_.isActive() ? "暂停" : "播放"); stepLabel_->setText(QString("%1 / %2").arg(index_ + 1).arg(replay_.count()));
}
void Window::togglePlayback() {
    if (playback_.isActive()) playback_.stop();
    else { if (index_ + 1 >= replay_.count()) seek(-1, false); playback_.start(); }
    updateControls();
}
void Window::updateInspector(const World& world) {
    inspector_->clear();
    auto* variables = new QTreeWidgetItem(inspector_, {"观察变量", QString::number(world.variables.size())});
    for (auto it = world.variables.begin(); it != world.variables.end(); ++it) {
        QString value = it->isBool() ? (it->toBool() ? "true" : "false") : it->isString() ? it->toString() : QString::number(it->toInt());
        new QTreeWidgetItem(variables, {it.key(), value});
    }
    for (auto it = world.structures.begin(); it != world.structures.end(); ++it) {
        auto s = it.value();
        auto* item = new QTreeWidgetItem(inspector_, {s.value("name").toString(), structureText(s.value("type").toString())});
        new QTreeWidgetItem(item, {"节点数", QString::number(s.value("nodes").toArray().size())});
        for (const auto& field : {"capacity", "head", "tail"}) if (s.contains(field)) new QTreeWidgetItem(item, {field, QString::number(s.value(field).toInt())});
        if (!world.visits.value(it.key()).isEmpty()) {
            auto* visits = new QTreeWidgetItem(item, {"访问记录", world.visits.value(it.key()).join(" → ")});
            visits->setToolTip(1, world.visits.value(it.key()).join(" → "));
        }
        auto* nodes = new QTreeWidgetItem(item, {"节点身份", "id ≠ value"});
        for (auto n : s.value("nodes").toArray()) {
            auto node = n.toObject(); new QTreeWidgetItem(nodes, {node.value("id").toString(), QString::number(node.value("value").toInt())});
        }
        item->setExpanded(true);
    }
    variables->setExpanded(true);
}

void Window::openCode() {
    if (!confirmDiscard()) return;
    auto path = QFileDialog::getOpenFileName(this, "打开代码", root_, "代码 (*.py *.cpp);;所有文件 (*)");
    if (path.isEmpty()) return;
    QFile file(path); if (!file.open(QIODevice::ReadOnly)) { QMessageBox::warning(this, "打开失败", file.errorString()); return; }
    if (file.size() > 1024 * 1024) { QMessageBox::warning(this, "文件过大", "编辑器接受最大 1 MiB 的单文件源码。"); return; }
    QSignalBlocker block(language_); language_->setCurrentIndex(path.endsWith(".py", Qt::CaseInsensitive) ? 0 : 1);
    loading_ = true; editor_->setLanguage(language_->currentData().toString()); editor_->setPlainText(QString::fromUtf8(file.readAll()));
    loading_ = false; editor_->document()->setModified(false); currentFile_ = path; invalidate();
}
bool Window::saveCode() {
    if (runner_->busy()) return false;
    auto path = currentFile_;
    if (path.isEmpty()) path = QFileDialog::getSaveFileName(this, "保存代码", root_ + (language_->currentData() == "cpp" ? "/program.cpp" : "/program.py"), "代码 (*.py *.cpp)");
    if (path.isEmpty()) return false;
    QFile file(path); if (!file.open(QIODevice::WriteOnly) || file.write(editor_->toPlainText().toUtf8()) < 0) {
        QMessageBox::warning(this, "保存失败", file.errorString()); return false;
    }
    currentFile_ = path; editor_->document()->setModified(false); status_->setText("已保存：" + path); return true;
}
void Window::loadSettings() {
    // Automated GUI tests must not depend on a developer's local tool config.
    if (qEnvironmentVariableIsSet("AM_IGNORE_LOCAL_SETTINGS")) return;
    QFile file(root_ + "/local.settings.json"); if (!file.open(QIODevice::ReadOnly)) return;
    QByteArray bytes = file.readAll();
    // Editors such as Windows PowerShell 5 write a UTF-8 BOM; QJsonDocument
    // rejects it, which would silently drop the user's settings.
    if (bytes.startsWith("\xEF\xBB\xBF")) bytes.remove(0, 3);
    auto config = QJsonDocument::fromJson(bytes).object();
    tools_.python = config.value("python").toString(tools_.python);
    tools_.compiler = config.value("compiler").toString(tools_.compiler);
    tools_.compileTimeout = qBound(1000, config.value("compile_timeout_ms").toInt(30000), 300000);
    tools_.runTimeout = qBound(50, config.value("run_timeout_ms").toInt(10000), 300000);
    tools_.autoTrace = config.value("auto_trace").toBool(false);
}
void Window::configureTools() {
    if (runner_->busy()) return;
    QDialog dialog(this); dialog.setWindowTitle("本机工具设置 · 不提交 Git"); dialog.setMinimumWidth(650); auto* layout = new QFormLayout(&dialog);
    auto* python = new QLineEdit(tools_.python); auto* compiler = new QLineEdit(tools_.compiler);
    auto* compileTime = new QSpinBox; compileTime->setRange(1000, 300000); compileTime->setValue(tools_.compileTimeout); compileTime->setSuffix(" ms");
    auto* runTime = new QSpinBox; runTime->setRange(50, 300000); runTime->setValue(tools_.runTimeout); runTime->setSuffix(" ms");
    auto* autoTrace = new QCheckBox("Python 自动推断（无需 algomotion；C++ 仍使用 SDK）");
    autoTrace->setChecked(tools_.autoTrace);
    layout->addRow("Python 可执行文件", python); layout->addRow("C++ 编译器", compiler); layout->addRow("编译限时", compileTime); layout->addRow("运行限时", runTime);
    layout->addRow("代码模式", autoTrace);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel); layout->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept); connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    tools_.python = python->text(); tools_.compiler = compiler->text(); tools_.compileTimeout = compileTime->value(); tools_.runTimeout = runTime->value();
    tools_.autoTrace = autoTrace->isChecked();
    QJsonObject config{{"python", tools_.python}, {"compiler", tools_.compiler}, {"compile_timeout_ms", tools_.compileTimeout}, {"run_timeout_ms", tools_.runTimeout}, {"auto_trace", tools_.autoTrace}};
    QFile file(root_ + "/local.settings.json");
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(config).toJson()) < 0) QMessageBox::warning(this, "保存设置失败", file.errorString());
}
void Window::captureScreenshot() {
    auto path = QFileDialog::getSaveFileName(this, "保存当前结构图", root_ + "/structure.png", "PNG (*.png)");
    if (!path.isEmpty() && !canvas_->saveImage(path)) QMessageBox::warning(this, "保存失败", "无法写入 PNG 文件");
}
void Window::closeEvent(QCloseEvent* event) {
    if (runner_->busy()) { runner_->cancel(); event->ignore(); return; }
    if (confirmDiscard()) event->accept(); else event->ignore();
}

bool Window::smokeTest() {
    return editor_->toPlainText().contains("algomotion") && examples_->count() == 8
        && canvas_->scene() && !runner_->busy();
}

void Window::captureDemo(const QString& file, const QString& example, const QString& language) {
    { QSignalBlocker block(language_); language_->setCurrentIndex(language == "cpp" ? 1 : 0); }
    examples_->setCurrentIndex(qMax(0, examples_->findData(example))); loadExample();
    connect(runner_, &Runner::finished, this, [this, file, example](const QString&, bool success, const QString&) {
        if (!success) { QCoreApplication::exit(1); return; }
        int target = example == "linear" ? 15 : example == "tree" ? 10 : example == "graph" ? 12 : replay_.count() - 1;
        seek(qMin(target, replay_.count() - 1), false); canvas_->fitContent();
        QTimer::singleShot(250, this, [this, file] {
            bool saved = grab().save(file); QCoreApplication::exit(saved ? 0 : 1);
        });
    });
    execute();
}
