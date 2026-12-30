// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Theme.h"

#include <QApplication>
#include <QMap>
#include <QPalette>
#include <QStyleFactory>

namespace ojp::theme {

Scheme schemeFromName(const QString &name)
{
    return name == QLatin1String("light") ? Scheme::Light : Scheme::Dark;
}

QString schemeName(Scheme scheme)
{
    return scheme == Scheme::Light ? QStringLiteral("light") : QStringLiteral("dark");
}

void apply(QApplication &app, Scheme scheme)
{
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    // The colours used by the custom-painted widgets, then the style sheet tokens.
    QMap<QString, QString> tokens;
    if (scheme == Scheme::Light) {
        kBackground = QColor(0xee, 0xf0, 0xf3);
        kPanel = QColor(0xff, 0xff, 0xff);
        kButtonEmpty = QColor(0xe1, 0xe4, 0xea);
        kButtonReady = QColor(0xd0, 0xd6, 0xdf);
        kButtonMissing = QColor(0xf2, 0xc6, 0xc9);
        kMissingText = QColor(0x8c, 0x1d, 0x24);
        kText = QColor(0x1d, 0x20, 0x25);
        kTextDim = QColor(0x5f, 0x66, 0x72);
        kAccent = QColor(0x1f, 0x78, 0xd1);
        kHighlightedText = Qt::white;
        kIsLight = true;
        // The clock stays a dark screen, a softer one than in the dark scheme.
        kDisplay = QColor(0x2b, 0x30, 0x38);
        kDisplayText = QColor(0x7c, 0xf0, 0x9a);
        kDisplayDim = QColor(0x8a, 0x91, 0x9c);
        kDisplayEdge = QColor(255, 255, 255, 25);
        kDisplayTrack = QColor(255, 255, 255, 14);
        kDisplayMark = QColor(0xe8, 0xea, 0xed);
        kDisplayGuide = QColor(255, 255, 255, 90);
        tokens = {{"border", "#aab1bd"}, {"btn", "#e4e7ec"}, {"btnHover", "#d8dce3"}, {"btnPressed", "#c9ced7"},
                  {"disabledText", "#9aa1ac"}, {"subtle", "#dde1e7"}, {"accent", "#1f78d1"}, {"onAccent", "#ffffff"},
                  {"title", "#1a62ab"}, {"line", "#c5cad3"}, {"tabSel", "#ffffff"}, {"tabHover", "#e9ecf0"},
                  {"itemHover", "#e5e9ef"}, {"handle", "#ffffff"}, {"dim", "#5f6672"}, {"handleHover", "#f2f5f9"},
                  {"panel", "#ffffff"}, {"text", "#1d2025"}, {"scrollHover", "#8b93a0"}, {"field", "#ffffff"}};
    } else {
        kBackground = QColor(0x1b, 0x1e, 0x23);
        kPanel = QColor(0x23, 0x27, 0x2e);
        kButtonEmpty = QColor(0x2a, 0x2e, 0x35);
        kButtonReady = QColor(0x3b, 0x42, 0x50);
        kButtonMissing = QColor(0x5a, 0x2a, 0x2e);
        kMissingText = QColor(0xff, 0x9a, 0x9a);
        kText = QColor(0xe8, 0xea, 0xed);
        kTextDim = QColor(0x8a, 0x91, 0x9c);
        kAccent = QColor(0x4f, 0xa3, 0xff);
        kHighlightedText = Qt::black;
        kIsLight = false;
        kDisplay = QColor(0x0d, 0x12, 0x10);
        kDisplayText = QColor(0x7c, 0xf0, 0x9a);
        kDisplayDim = QColor(0x8a, 0x91, 0x9c);
        kDisplayEdge = QColor(255, 255, 255, 25);
        kDisplayTrack = QColor(255, 255, 255, 14);
        kDisplayMark = QColor(0xe8, 0xea, 0xed);
        kDisplayGuide = QColor(255, 255, 255, 90);
        tokens = {{"border", "#4a5260"}, {"btn", "#333944"}, {"btnHover", "#3d4452"}, {"btnPressed", "#2a2f38"},
                  {"disabledText", "#6b717c"}, {"subtle", "#2a2e35"}, {"accent", "#4fa3ff"}, {"onAccent", "#0d1117"},
                  {"title", "#8cc4ff"}, {"line", "#3a404b"}, {"tabSel", "#3b4250"}, {"tabHover", "#323843"},
                  {"itemHover", "#2f343d"}, {"handle", "#d5dae1"}, {"dim", "#8a919c"}, {"handleHover", "#ffffff"},
                  {"panel", "#23272e"}, {"text", "#e8eaed"}, {"scrollHover", "#5d6675"}, {"field", "#1f2329"}};
    }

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
    p.setColor(QPalette::HighlightedText, kHighlightedText);
    p.setColor(QPalette::Link, kAccent);
    p.setColor(QPalette::PlaceholderText, kTextDim);
    p.setColor(QPalette::Disabled, QPalette::Text, kTextDim);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, kTextDim);
    p.setColor(QPalette::Disabled, QPalette::WindowText, kTextDim);
    // No embossed shadow under disabled text.
    p.setColor(QPalette::Disabled, QPalette::Light, Qt::transparent);
    app.setPalette(p);

    // Toggle buttons light up when active, like the console buttons of a studio.
    QString css = QStringLiteral(
        "QPushButton { padding: 6px 12px; border-radius: 4px; border: 1px solid @border@;"
        "  background: @btn@; }"
        "QPushButton:hover { background: @btnHover@; }"
        "QPushButton:pressed { background: @btnPressed@; }"
        "QPushButton:disabled { color: @disabledText@; background: @subtle@; }"
        "QPushButton:checked { background: @accent@; color: @onAccent@; border-color: @title@; font-weight: bold; }"
        // The bar under the grid has to fit a small screen, in every language.
        "#controlBar QPushButton { padding-left: 6px; padding-right: 6px; }"
        "QPushButton#automix:checked { background: #3cc8c8; border-color: #8fe5e5; }"
        "QPushButton#autorepeat:checked { background: #e6d23a; border-color: #f3e88e; }"
        "QPushButton#touch:checked { background: #46c95a; border-color: #95e59f; }"
        "QPushButton#prelisten:checked { background: #2a9d8a; border-color: #6fe0cd; }"
        "QPushButton#assign:checked { background: #d06ce0; border-color: #e8aef0; }"
        "QPushButton#announce:checked { background: #7f9cff; border-color: #b9c9ff; }"
        "QPushButton#stopall { background: #8e2b2b; border-color: #c25555; font-weight: bold; }"
        "QPushButton#stopall:hover { background: #a83434; }"
        "QTabWidget::pane { border: 1px solid @line@; border-radius: 4px; }"
        "QTabBar::tab { padding: 6px 5px; background: @subtle@; border: 1px solid @line@;"
        "  border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
        "QTabBar::tab:selected { background: @tabSel@; border-bottom: 2px solid @accent@; }"
        "QTabBar::tab:hover:!selected { background: @tabHover@; }"
        "QListWidget { font-size: 11pt; }"
        "QListWidget::item { padding: 4px; }"
        "QListWidget::item:selected { background: @accent@; color: @onAccent@; border-radius: 3px; }"
        "QListWidget::item:hover:!selected { background: @itemHover@; border-radius: 3px; }"
        // Sections of a dialog: a quiet frame and a title that reads as a title.
        "QGroupBox { border: 1px solid @line@; border-radius: 6px; margin-top: 18px; padding-top: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 10px;"
        "  padding: 0 4px; color: @title@; font-weight: bold; }"
        // Fields: one shape everywhere, and a clear focus.
        "QLineEdit, QComboBox, QKeySequenceEdit { border: 1px solid @border@;"
        "  border-radius: 4px; padding: 4px 6px; background: @field@; selection-background-color: @accent@;"
        "  selection-color: @onAccent@; }"
        "QLineEdit:focus, QComboBox:focus,"
        "  QKeySequenceEdit:focus { border-color: @accent@; }"
        "QLineEdit:disabled, QComboBox:disabled { color: @disabledText@;"
        "  background: @panel@; border-color: @line@; }"
        "QComboBox QAbstractItemView { background: @panel@; border: 1px solid @border@;"
        "  selection-background-color: @accent@; selection-color: @onAccent@; outline: none; }"
        // Sliders: a thicker groove filled up to the handle, and a handle that is easy to grab.
        "QSlider::groove:horizontal { height: 6px; border-radius: 3px; background: @line@; }"
        "QSlider::sub-page:horizontal { border-radius: 3px; background: @accent@; }"
        "QSlider::handle:horizontal { width: 16px; height: 16px; margin: -6px 0; border-radius: 8px;"
        "  background: @handle@; border: 1px solid @dim@; }"
        "QSlider::handle:horizontal:hover { background: @handleHover@; }"
        "QSlider::groove:vertical { width: 6px; border-radius: 3px; background: @line@; }"
        "QSlider::add-page:vertical { border-radius: 3px; background: @accent@; }"
        "QSlider::handle:vertical { width: 16px; height: 16px; margin: 0 -6px; border-radius: 8px;"
        "  background: @handle@; border: 1px solid @dim@; }"
        "QSlider::handle:vertical:hover { background: @handleHover@; }"
        "QSlider:disabled { opacity: 0.5; }"
        // Menus and tooltips.
        "QMenu { background: @panel@; border: 1px solid @border@; padding: 4px; }"
        "QMenu::item { padding: 5px 24px 5px 22px; border-radius: 3px; }"
        "QMenu::item:selected { background: @accent@; color: @onAccent@; }"
        "QMenu::item:disabled { color: @disabledText@; }"
        "QMenu::separator { height: 1px; background: @line@; margin: 4px 6px; }"
        "QToolTip { background: @panel@; color: @text@; border: 1px solid @border@; padding: 4px; }"
        // Slim scroll bars that stay out of the way.
        "QScrollBar:vertical { width: 12px; background: transparent; margin: 0; }"
        "QScrollBar::handle:vertical { min-height: 24px; border-radius: 4px; background: @border@; margin: 2px; }"
        "QScrollBar::handle:vertical:hover { background: @scrollHover@; }"
        "QScrollBar:horizontal { height: 12px; background: transparent; margin: 0; }"
        "QScrollBar::handle:horizontal { min-width: 24px; border-radius: 4px; background: @border@; margin: 2px; }"
        "QScrollBar::handle:horizontal:hover { background: @scrollHover@; }"
        "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }"
        "QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }"
        "QStatusBar { color: @dim@; }"
        "QFrame#hotseparator { color: @border@; }");
    for (auto it = tokens.constBegin(); it != tokens.constEnd(); ++it)
        css.replace(QLatin1Char('@') + it.key() + QLatin1Char('@'), it.value());
    app.setStyleSheet(css);
}

} // namespace ojp::theme
