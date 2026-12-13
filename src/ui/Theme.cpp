// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Theme.h"

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

namespace ojp::theme {

void apply(QApplication &app)
{
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QPalette p;
    p.setColor(QPalette::Window, kBackground);
    p.setColor(QPalette::WindowText, kText);
    p.setColor(QPalette::Base, kPanel);
    p.setColor(QPalette::AlternateBase, kButtonEmpty);
    p.setColor(QPalette::ToolTipBase, kPanel);
    p.setColor(QPalette::ToolTipText, kText);
    p.setColor(QPalette::Text, kText);
    p.setColor(QPalette::Button, kButtonReady);
    p.setColor(QPalette::ButtonText, kText);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Highlight, kAccent);
    p.setColor(QPalette::HighlightedText, Qt::black);
    p.setColor(QPalette::Link, kAccent);
    p.setColor(QPalette::PlaceholderText, kTextDim);
    p.setColor(QPalette::Disabled, QPalette::Text, kTextDim);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, kTextDim);
    p.setColor(QPalette::Disabled, QPalette::WindowText, kTextDim);
    // No embossed shadow under disabled text.
    p.setColor(QPalette::Disabled, QPalette::Light, Qt::transparent);
    app.setPalette(p);

    // Toggle buttons light up when active, like the console buttons of a studio.
    app.setStyleSheet(QStringLiteral(
        "QPushButton { padding: 6px 12px; border-radius: 4px; border: 1px solid #4a5260;"
        "  background: #333944; }"
        "QPushButton:hover { background: #3d4452; }"
        "QPushButton:pressed { background: #2a2f38; }"
        "QPushButton:disabled { color: #6b717c; background: #2a2e35; }"
        "QPushButton:checked { background: #4fa3ff; color: #0d1117; border-color: #8cc4ff; font-weight: bold; }"
        "QPushButton#automix:checked { background: #3cc8c8; border-color: #8fe5e5; }"
        "QPushButton#autorepeat:checked { background: #e6d23a; border-color: #f3e88e; }"
        "QPushButton#touch:checked { background: #46c95a; border-color: #95e59f; }"
        "QPushButton#assign:checked { background: #d06ce0; border-color: #e8aef0; }"
        "QPushButton#announce:checked { background: #7f9cff; border-color: #b9c9ff; }"
        "QPushButton#stopall { background: #8e2b2b; border-color: #c25555; font-weight: bold; }"
        "QPushButton#stopall:hover { background: #a83434; }"
        "QTabWidget::pane { border: 1px solid #3a404b; border-radius: 4px; }"
        "QTabBar::tab { padding: 6px 10px; background: #2a2e35; border: 1px solid #3a404b;"
        "  border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
        "QTabBar::tab:selected { background: #3b4250; }"
        "QListWidget { font-size: 11pt; }"
        "QListWidget::item { padding: 4px; }"
        "QListWidget::item:selected { background: #4fa3ff; color: #0d1117; }"));
}

} // namespace ojp::theme
