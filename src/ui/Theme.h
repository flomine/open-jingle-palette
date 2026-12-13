// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QColor>

class QApplication;

namespace ojp::theme {

// Colours shared by the custom widgets. The dark scheme keeps the screen
// readable in a dimmed studio.
inline const QColor kBackground(0x1b, 0x1e, 0x23);
inline const QColor kPanel(0x23, 0x27, 0x2e);
inline const QColor kButtonEmpty(0x2a, 0x2e, 0x35);
inline const QColor kButtonReady(0x3b, 0x42, 0x50);
inline const QColor kButtonPlaying(0x2e, 0x9e, 0x47);
inline const QColor kButtonFading(0x6d, 0x8f, 0x3a);
inline const QColor kButtonPaused(0xc9, 0x9a, 0x22);
inline const QColor kButtonMissing(0x5a, 0x2a, 0x2e);
inline const QColor kText(0xe8, 0xea, 0xed);
inline const QColor kTextDim(0x8a, 0x91, 0x9c);
inline const QColor kAccent(0x4f, 0xa3, 0xff);
inline const QColor kModeAssign(0xd0, 0x6c, 0xe0);
inline const QColor kModeAnnounce(0x7f, 0x9c, 0xff);
inline const QColor kDisplay(0x0d, 0x12, 0x10);
inline const QColor kDisplayText(0x7c, 0xf0, 0x9a);

void apply(QApplication &app);

} // namespace ojp::theme
