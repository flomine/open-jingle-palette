// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QDialog>
#include <QList>
#include <QVector>

#include <functional>

class QCheckBox;
class QComboBox;
class QGridLayout;
class QLabel;
class QSlider;
class QTabWidget;
class QVBoxLayout;

namespace ojp {

// Volume and sound effects of one button. Every change is applied at once
// through the `preview` callback so that it can be heard while playing.
class EffectsDialog : public QDialog {
    Q_OBJECT
public:
    EffectsDialog(const Jingle &jingle, std::function<void(const Jingle &)> preview,
                  std::function<void()> playToggle, bool volumeInPercent = false, QWidget *parent = nullptr);

    const Jingle &jingle() const { return m_jingle; }

private:
    void changed();
    void loadValues();
    QWidget *tabOf(const QList<QWidget *> &groups);
    QWidget *buildVolume();
    QWidget *buildEqualizer();
    QWidget *buildFilters();
    QWidget *buildPanAndFades();
    QWidget *buildReverb();
    QWidget *buildEcho();
    QWidget *buildDistortion();
    QWidget *buildBitCrusher();
    QWidget *buildCompressor();
    QWidget *buildLimiter();
    QWidget *buildSpeed();
    QWidget *buildPresets();
    QWidget *buildReverse();
    QWidget *buildLoop();
    QWidget *buildVariation();
    // Adds a labelled slider bound to `value`; the slider moves by 1/steps.
    QSlider *addValueRow(QGridLayout *grid, int row, const QString &label, double *value, double minimum,
                         double maximum, int steps, std::function<QString(double)> format);

    Jingle m_jingle;
    const Jingle m_original;
    std::function<void(const Jingle &)> m_preview;
    bool m_loading = false;
    bool m_percent = false; // volume slider in % of the original level instead of dB

    QTabWidget *m_tabs = nullptr;
    QSlider *m_volume = nullptr;
    QLabel *m_volumeLabel = nullptr;
    QComboBox *m_curve = nullptr;
    QCheckBox *m_reverse = nullptr;
    QComboBox *m_presets = nullptr;
    QVector<QSlider *> m_bands;
    QVector<QLabel *> m_bandLabels;
    struct ValueRow {
        QSlider *slider;
        QLabel *label;
        double *value;
        int steps;
        std::function<QString(double)> format;
        // Rows whose slider does not move linearly (the frequencies) map their own values.
        std::function<int(double)> toSlider;
        std::function<double(int)> fromSlider;
    };
    QVector<ValueRow> m_rows;
};

} // namespace ojp
