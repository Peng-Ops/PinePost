#include "editor.h"
#include <QPainter>
#include <QPaintEvent>
#include <QRegularExpression>
#include <QTextBlock>

namespace {
class Gutter : public QWidget {
    CodeEditor* editor_;
public:
    explicit Gutter(CodeEditor* editor) : QWidget(editor), editor_(editor) {}
    void paintEvent(QPaintEvent* event) override { editor_->paintGutter(event); }
};
class Highlighter : public QSyntaxHighlighter {
public:
    QString language = "python";
    explicit Highlighter(QTextDocument* document) : QSyntaxHighlighter(document) {}
    void highlightBlock(const QString& line) override {
        auto apply = [&](const QString& pattern, QColor color, bool bold = false) {
            QTextCharFormat style; style.setForeground(color); style.setFontWeight(bold ? QFont::DemiBold : QFont::Normal);
            auto matches = QRegularExpression(pattern).globalMatch(line);
            while (matches.hasNext()) { auto match = matches.next(); setFormat(match.capturedStart(), match.capturedLength(), style); }
        };
        apply(language == "python"
            ? "\\b(import|from|as|for|while|if|else|elif|in|def|return|class|try|except|raise|True|False|None|print|range|len|with|and|or|not)\\b"
            : "\\b(include|int|bool|auto|const|void|return|for|while|if|else|std|class|public|private|true|false|try|catch|throw|using|namespace)\\b", QColor("#8b49a6"), true);
        apply("\\b(SeqList|LinkedList|Stack|Queue|BinaryTree|Graph|AM_STEP|AM_WATCH|watch)\\b", QColor("#087f8c"), true);
        apply("\\b[0-9]+\\b", QColor("#b36521"));
        apply("\"(?:[^\"\\\\]|\\\\.)*\"|'(?:[^'\\\\]|\\\\.)*'", QColor("#348259"));
        apply(language == "python" ? "#.*$" : "//.*$", QColor("#8d9aa3"));
    }
};
}

CodeEditor::CodeEditor(QWidget* parent) : QPlainTextEdit(parent), gutter_(new Gutter(this)), highlighter_(new Highlighter(document())) {
    setFont(QFont("Consolas", 11)); setLineWrapMode(NoWrap);
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);
    connect(this, &QPlainTextEdit::blockCountChanged, this, [this] { setViewportMargins(gutterWidth(), 0, 0, 0); });
    connect(this, &QPlainTextEdit::updateRequest, this, [this](QRect rect, int dy) {
        if (dy) gutter_->scroll(0, dy); else gutter_->update(0, rect.y(), gutter_->width(), rect.height());
    });
    setViewportMargins(gutterWidth(), 0, 0, 0);
}
int CodeEditor::gutterWidth() const {
    int digits = QString::number(qMax(1, blockCount())).size();
    return 16 + fontMetrics().horizontalAdvance('9') * digits;
}
void CodeEditor::resizeEvent(QResizeEvent* event) {
    QPlainTextEdit::resizeEvent(event);
    gutter_->setGeometry(QRect(contentsRect().left(), contentsRect().top(), gutterWidth(), contentsRect().height()));
}
void CodeEditor::paintGutter(QPaintEvent* event) {
    QPainter painter(gutter_); painter.fillRect(event->rect(), QColor("#f3f6f8"));
    QTextBlock block = firstVisibleBlock(); int number = block.blockNumber();
    int top = int(blockBoundingGeometry(block).translated(contentOffset()).top());
    while (block.isValid() && top <= event->rect().bottom()) {
        int height = int(blockBoundingRect(block).height());
        if (block.isVisible() && top + height >= event->rect().top()) {
            painter.setPen(number + 1 == executionLine_ ? QColor("#b77512") : QColor("#8a9aa5"));
            painter.drawText(0, top, gutter_->width() - 6, fontMetrics().height(), Qt::AlignRight, QString::number(number + 1));
        }
        block = block.next(); top += height; ++number;
    }
}
void CodeEditor::setExecutionLine(int line) {
    executionLine_ = line;
    QList<QTextEdit::ExtraSelection> selections;
    if (line > 0 && line <= blockCount()) {
        QTextEdit::ExtraSelection selection;
        selection.format.setBackground(QColor("#fff0c9"));
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = QTextCursor(document()->findBlockByNumber(line - 1)); selections.append(selection);
        setTextCursor(selection.cursor); ensureCursorVisible();
    }
    setExtraSelections(selections); gutter_->update();
}
void CodeEditor::setLanguage(const QString& language) {
    static_cast<Highlighter*>(highlighter_)->language = language; highlighter_->rehighlight();
}
