// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QDialog>
#include <QVector>

#include <functional>

class QLabel;
class QSlider;
class QVBoxLayout;

namespace ojp {

// Volume and sound effects of one button. Every change is applied at once
// through the `preview` callback so that it can be heard while playing.
class EffectsDialog : public QDialog {
    Q_OBJECT
public:
    EffectsDialog(const Jingle &jingle, std::function<void(const Jingle &)> preview,
                  std::function<void()> playToggle, QWidget *parent = nullptr);

    const Jingle &jingle() const { return m_jingle; }

private:
    void changed();
    void loadValues();
    QWidget *buildVolume();
    QWidget *buildEqualizer();

    Jingle m_jingle;
    const Jingle m_original;
    std::function<void(const Jingle &)> m_preview;
    bool m_loading = false;

    QSlider *m_volume = nullptr;
    QLabel *m_volumeLabel = nullptr;
    QVector<QSlider *> m_bands;
    QVector<QLabel *> m_bandLabels;
};

} // namespace ojp
