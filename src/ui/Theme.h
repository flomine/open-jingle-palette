// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QColor>
#include <QString>

#include <algorithm>
#include <cmath>

class QApplication;

namespace ojp::theme {

// Relative luminance of a colour, as defined by WCAG 2 (0 = black, 1 = white).
inline double relativeLuminance(const QColor &colour)
{
    auto channel = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * channel(colour.redF()) + 0.7152 * channel(colour.greenF()) + 0.0722 * channel(colour.blueF());
}

// Contrast ratio between two colours, from 1 (identical) to 21 (black on white).
inline double contrastRatio(const QColor &a, const QColor &b)
{
    const double la = relativeLuminance(a);
    const double lb = relativeLuminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

// The dark ink used on light backgrounds.
inline const QColor kInkDark(0x1b, 0x1e, 0x23);

// Whether dark ink is more readable than light ink on this background. Whichever is
// picked reaches a contrast of at least 3.5:1 on any colour (3:1 is the WCAG level for large text).
inline bool prefersDarkInk(const QColor &background)
{
    return contrastRatio(kInkDark, background) >= contrastRatio(QColor(0xe8, 0xea, 0xed), background);
}

} // namespace ojp::theme

namespace ojp::theme {

// Colours shared by the custom widgets. The dark scheme keeps the screen
// readable in a dimmed studio; the light one suits a bright room. The ones
// that depend on the scheme are reassigned by apply().
inline QColor kBackground(0x1b, 0x1e, 0x23);
inline QColor kPanel(0x23, 0x27, 0x2e);
inline QColor kButtonEmpty(0x2a, 0x2e, 0x35);
inline QColor kButtonReady(0x3b, 0x42, 0x50);
inline const QColor kButtonPlaying(0x2e, 0x9e, 0x47);
inline const QColor kButtonFading(0x6d, 0x8f, 0x3a);
inline const QColor kButtonPaused(0xc9, 0x9a, 0x22);
inline QColor kButtonMissing(0x5a, 0x2a, 0x2e);
inline QColor kMissingText(0xff, 0x9a, 0x9a);
inline QColor kHighlightedText(Qt::black);
// Text on the coloured states of a jingle button: always light, whatever the scheme.
inline const QColor kTextOnColour(0xe8, 0xea, 0xed);
inline QColor kText(0xe8, 0xea, 0xed);
inline QColor kTextDim(0x8a, 0x91, 0x9c);
inline QColor kAccent(0x4f, 0xa3, 0xff);
inline const QColor kModeAssign(0xd0, 0x6c, 0xe0);
inline const QColor kModePreListen(0x3d, 0xc9, 0xb0);
inline const QColor kModeAnnounce(0x7f, 0x9c, 0xff);
// The clock and the level meter: dark in the dark scheme, grey in the light one.
inline QColor kDisplay(0x0d, 0x12, 0x10);
inline QColor kDisplayText(0x7c, 0xf0, 0x9a);
inline QColor kDisplayDim(0x8a, 0x91, 0x9c);
inline QColor kDisplayEdge(255, 255, 255, 25);   // outline of the panels
inline QColor kDisplayTrack(255, 255, 255, 14);  // empty part of a meter bar
inline QColor kDisplayMark(0xe8, 0xea, 0xed);    // peak hold line
inline QColor kDisplayGuide(255, 255, 255, 90);  // 0 dB guide
// The end-of-jingle warning is dark red in both schemes.
inline const QColor kWarningText(0x7c, 0xf0, 0x9a);
inline bool kIsLight = false;

enum class Scheme { Dark, Light };

Scheme schemeFromName(const QString &name); // "light", anything else is dark
QString schemeName(Scheme scheme);

// Sets the palette, the style sheet and the shared colours. Can be called
// again to switch scheme while the application runs.
void apply(QApplication &app, Scheme scheme = Scheme::Dark);

} // namespace ojp::theme
