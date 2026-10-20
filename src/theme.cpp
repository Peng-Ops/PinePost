#include "theme.h"
#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleHints>

void applyTheme(QApplication& app) {
    app.setStyle("Fusion"); app.setFont(QFont("Microsoft YaHei UI", 10));
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
#endif
    // A white stylesheet background alone still inherits white text from a dark
    // Windows palette. Define both foregrounds and backgrounds for every group.
    QPalette palette;
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        palette.setColor(group, QPalette::Window, QColor("#f6f8fa"));
        palette.setColor(group, QPalette::Base, Qt::white);
        palette.setColor(group, QPalette::AlternateBase, QColor("#edf3f6"));
        palette.setColor(group, QPalette::Button, QColor("#edf3f6"));
        palette.setColor(group, QPalette::ToolTipBase, Qt::white);
        for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText, QPalette::ToolTipText})
            palette.setColor(group, role, QColor(group == QPalette::Disabled ? "#84959f" : "#193545"));
        palette.setColor(group, QPalette::Highlight, QColor("#bce4e7"));
        palette.setColor(group, QPalette::HighlightedText, QColor("#193545"));
        palette.setColor(group, QPalette::PlaceholderText, QColor("#647985"));
        palette.setColor(group, QPalette::Link, QColor("#087f8c"));
        palette.setColor(group, QPalette::LinkVisited, QColor("#70438f"));
        palette.setColor(group, QPalette::Light, Qt::white);
        palette.setColor(group, QPalette::Midlight, QColor("#edf3f6"));
        palette.setColor(group, QPalette::Mid, QColor("#c2d1d9"));
        palette.setColor(group, QPalette::Dark, QColor("#8a9da8"));
        palette.setColor(group, QPalette::Shadow, QColor("#647985"));
    }
    app.setPalette(palette);
    app.setStyleSheet(R"(
        QWidget { color: #193545; }
        QMainWindow { background: #f6f8fa; }
        QLabel#brand { color: #123d4d; font-size: 24px; font-weight: 700; }
        QLabel#muted { color: #718390; }
        QPushButton { padding: 6px 12px; border: 1px solid #d3e0e6; border-radius: 5px; background: white; color: #21404d; }
        QPushButton:hover { background: #e7f2f4; }
        QPushButton:disabled { color: #a6b2b9; background: #f0f3f5; }
        QPushButton#primary { background: #087f8c; color: white; border: 0; }
        QComboBox { padding: 5px; min-width: 90px; background: white; color: #193545; }
        QPlainTextEdit, QTreeWidget, QLineEdit, QSpinBox {
            border: 1px solid #dce5e9; background: white; color: #193545;
            selection-background-color: #bce4e7; selection-color: #193545;
        }
        QComboBox QAbstractItemView { background: white; color: #193545; selection-background-color: #bce4e7; selection-color: #193545; }
        QHeaderView::section { background: #edf3f6; color: #193545; border: 1px solid #dce5e9; padding: 3px; }
        QMenuBar, QMenu { background: #f6f8fa; color: #193545; }
        QMenuBar::item:selected, QMenu::item:selected { background: #dceef0; color: #193545; }
        QTabBar::tab { background: #edf3f6; color: #193545; padding: 4px 10px; }
        QTabBar::tab:selected { background: white; }
        QSplitter::handle { background: #e5ecef; }
        QStatusBar { color: #647985; }
    )");
}
