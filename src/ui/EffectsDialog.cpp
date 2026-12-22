// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "EffectsDialog.h"

#include "audio/EffectPresets.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTabWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

// Sliders work in half decibels.
constexpr int kSteps = 2;
// In percent mode the volume slider covers the same range (-40 dB to +12 dB), in %.
constexpr int kMinPercent = 1;
constexpr int kMaxPercent = 400;

QString formatDb(double db)
{
    if (std::abs(db) < 0.05)
        return QStringLiteral("0 dB");
    return QStringLiteral("%1%2 dB").arg(db > 0 ? QStringLiteral("+") : QString()).arg(db, 0, 'f', 1);
}

QString formatPercent(double db)
{
    return QStringLiteral("%1 %").arg(std::lround(gainFromDb(db) * 100.0));
}

QString formatFrequency(double hz)
{
    if (hz >= 1000.0) {
        const double k = hz / 1000.0;
        return k == std::floor(k) ? QStringLiteral("%1k").arg(k, 0, 'f', 0) : QStringLiteral("%1k").arg(k, 0, 'f', 1);
    }
    return QString::number(hz, 'f', 0);
}

} // namespace

EffectsDialog::EffectsDialog(const Jingle &jingle, std::function<void(const Jingle &)> preview,
                             std::function<void()> playToggle, bool volumeInPercent, QWidget *parent)
    : QDialog(parent)
    , m_jingle(jingle)
    , m_original(jingle)
    , m_preview(std::move(preview))
    , m_percent(volumeInPercent)
{
    setWindowTitle(tr("Volume and effects – %1").arg(jingle.caption()));
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(buildVolume());
    layout->addWidget(buildPresets());
    // The effects are grouped in tabs, so that the window stays small however many there are.
    m_tabs = new QTabWidget(this);
    m_tabs->setUsesScrollButtons(false); // all the tabs stay visible; the window is as wide as they need
    m_tabs->addTab(tabOf({buildEqualizer(), buildFilters()}), tr("Tone"));
    m_tabs->addTab(tabOf({buildReverb(), buildEcho()}), tr("Space"));
    m_tabs->addTab(tabOf({buildCompressor(), buildLimiter()}), tr("Dynamics"));
    m_tabs->addTab(tabOf({buildDistortion(), buildBitCrusher()}), tr("Distortion"));
    m_tabs->addTab(tabOf({buildPanAndFades()}), tr("Pan and fades"));
    m_tabs->addTab(tabOf({buildSpeed()}), tr("Speed"));
    m_tabs->addTab(tabOf({buildReverse(), buildLoop(), buildVariation()}), tr("Playback"));
    layout->addWidget(m_tabs);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    auto *play = buttons->addButton(tr("Play / Stop"), QDialogButtonBox::ActionRole);
    connect(play, &QPushButton::clicked, this, [playToggle] {
        if (playToggle)
            playToggle();
    });
    auto *reset = buttons->addButton(tr("Reset all"), QDialogButtonBox::ResetRole);
    connect(reset, &QPushButton::clicked, this, [this] {
        m_jingle.gainDb = 0.0;
        m_jingle.effects = Effects();
        loadValues();
        changed();
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, [this] {
        m_jingle = m_original;
        if (m_preview)
            m_preview(m_jingle);
        reject();
    });
    layout->addWidget(buttons);
    loadValues();
}

QWidget *EffectsDialog::tabOf(const QList<QWidget *> &groups)
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    for (QWidget *group : groups)
        layout->addWidget(group);
    layout->addStretch(1);
    return page;
}

QWidget *EffectsDialog::buildVolume()
{
    auto *group = new QGroupBox(tr("Volume"), this);
    auto *row = new QHBoxLayout(group);
    m_volume = new QSlider(Qt::Horizontal, group);
    if (m_percent) {
        m_volume->setRange(kMinPercent, kMaxPercent);
        m_volume->setPageStep(10);
    } else {
        m_volume->setRange(-40 * kSteps, 12 * kSteps);
        m_volume->setPageStep(kSteps * 3);
    }
    m_volumeLabel = new QLabel(group);
    m_volumeLabel->setMinimumWidth(64);
    connect(m_volume, &QSlider::valueChanged, this, [this](int value) {
        // Loading values must not round the stored volume.
        if (m_loading)
            return;
        m_jingle.gainDb = m_percent ? std::round(dbFromGain(value / 100.0) * 100.0) / 100.0
                                    : static_cast<double>(value) / kSteps;
        changed();
    });
    row->addWidget(m_volume, 1);
    row->addWidget(m_volumeLabel);
    return group;
}

QWidget *EffectsDialog::buildEqualizer()
{
    auto *group = new QGroupBox(tr("Equalizer"), this);
    auto *grid = new QGridLayout(group);
    for (int band = 0; band < Effects::kBands; ++band) {
        auto *value = new QLabel(group);
        value->setAlignment(Qt::AlignCenter);
        value->setMinimumWidth(58);
        auto *slider = new QSlider(Qt::Vertical, group);
        slider->setRange(-static_cast<int>(Effects::kMaxBandGain) * kSteps, static_cast<int>(Effects::kMaxBandGain) * kSteps);
        slider->setTickPosition(QSlider::TicksBothSides);
        slider->setTickInterval(6 * kSteps);
        slider->setMinimumHeight(140);
        auto *frequency = new QLabel(formatFrequency(Effects::kBandFrequencies[band]) + tr(" Hz"), group);
        frequency->setAlignment(Qt::AlignCenter);
        connect(slider, &QSlider::valueChanged, this, [this, band](int v) {
            m_jingle.effects.eq[band] = static_cast<double>(v) / kSteps;
            changed();
        });
        grid->addWidget(value, 0, band);
        grid->addWidget(slider, 1, band, Qt::AlignHCenter);
        grid->addWidget(frequency, 2, band);
        m_bands.append(slider);
        m_bandLabels.append(value);
    }
    auto *flat = new QPushButton(tr("Flat"), group);
    connect(flat, &QPushButton::clicked, this, [this] {
        m_jingle.effects.eq = {};
        loadValues();
        changed();
    });
    grid->addWidget(flat, 3, 0, 1, Effects::kBands, Qt::AlignRight);
    return group;
}

QSlider *EffectsDialog::addValueRow(QGridLayout *grid, int row, const QString &label, double *value, double minimum,
                                    double maximum, int steps, std::function<QString(double)> format)
{
    auto *slider = new QSlider(Qt::Horizontal);
    slider->setRange(static_cast<int>(std::lround(minimum * steps)), static_cast<int>(std::lround(maximum * steps)));
    auto *text = new QLabel;
    text->setMinimumWidth(72);
    grid->addWidget(new QLabel(label), row, 0);
    grid->addWidget(slider, row, 1);
    grid->addWidget(text, row, 2);
    connect(slider, &QSlider::valueChanged, this, [this, value, steps](int v) {
        // Loading values must not round what is stored.
        if (m_loading)
            return;
        *value = static_cast<double>(v) / steps;
        changed();
    });
    m_rows.append({slider, text, value, steps, std::move(format), nullptr, nullptr});
    return slider;
}

QWidget *EffectsDialog::buildFilters()
{
    auto *group = new QGroupBox(tr("Filters"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    auto frequency = [](double hz) {
        if (hz <= 0.0)
            return tr("Off");
        return hz >= 1000.0 ? tr("%1 kHz").arg(hz / 1000.0, 0, 'f', 1) : tr("%1 Hz").arg(std::lround(hz));
    };
    // Both sliders go from 0 to 100 and follow the pitch, not the frequency: the high-pass
    // is off at the left end, the low-pass at the right end.
    auto addFilter = [&](int row, const QString &label, double *value, double minimum, double maximum, bool high) {
        auto *slider = new QSlider(Qt::Horizontal);
        slider->setRange(0, 100);
        auto *text = new QLabel;
        text->setMinimumWidth(72);
        grid->addWidget(new QLabel(label), row, 0);
        grid->addWidget(slider, row, 1);
        grid->addWidget(text, row, 2);
        const double span = std::log(maximum / minimum);
        auto toSlider = [=](double hz) {
            if (hz <= 0.0)
                return high ? 0 : 100;
            const double x = std::clamp(std::log(hz / minimum) / span, 0.0, 1.0);
            return high ? 1 + static_cast<int>(std::lround(x * 99.0)) : static_cast<int>(std::lround(x * 99.0));
        };
        auto fromSlider = [=](int v) {
            if (high ? v <= 0 : v >= 100)
                return 0.0;
            const double x = (high ? v - 1 : v) / 99.0;
            return std::round(minimum * std::exp(x * span));
        };
        connect(slider, &QSlider::valueChanged, this, [this, value, fromSlider](int v) {
            if (m_loading)
                return;
            *value = fromSlider(v);
            changed();
        });
        m_rows.append({slider, text, value, 1, frequency, toSlider, fromSlider});
        return slider;
    };
    addFilter(0, tr("High-pass:"), &m_jingle.effects.highPass, Effects::kMinHighPassHz, Effects::kMaxHighPassHz, true)
        ->setToolTip(tr("Cuts the low sounds: a thin, distant voice (telephone, walkie-talkie)"));
    addFilter(1, tr("Low-pass:"), &m_jingle.effects.lowPass, Effects::kMinLowPassHz, Effects::kMaxLowPassHz, false)
        ->setToolTip(tr("Cuts the high sounds: a muffled sound, as if heard from the next room"));
    return group;
}

QWidget *EffectsDialog::buildSpeed()
{
    auto *group = new QGroupBox(tr("Speed"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    auto signedPercent = [](double v) {
        return QStringLiteral("%1%2 %").arg(v > 0 ? QStringLiteral("+") : QString()).arg(std::lround(v));
    };
    addValueRow(grid, 0, tr("Tempo:"), &m_jingle.effects.tempo, Effects::kMinSpeedPercent, Effects::kMaxSpeedPercent,
                1, signedPercent)
        ->setToolTip(tr("Faster or slower, without changing the pitch"));
    addValueRow(grid, 1, tr("Pitch:"), &m_jingle.effects.pitch, -Effects::kMaxPitchSemitones,
                Effects::kMaxPitchSemitones, 2,
                [](double v) {
                    return tr("%1%2 st").arg(v > 0 ? QStringLiteral("+") : QString()).arg(v, 0, 'f', 1);
                })
        ->setToolTip(tr("Higher or lower, in semitones, without changing the tempo"));
    addValueRow(grid, 2, tr("Rate:"), &m_jingle.effects.rate, Effects::kMinSpeedPercent, Effects::kMaxSpeedPercent, 1,
                signedPercent)
        ->setToolTip(tr("Changes tempo and pitch together, like a turntable"));
    auto *note = new QLabel(tr("Speed changes are heard about one second later while playing."), group);
    note->setWordWrap(true);
    note->setEnabled(false);
    grid->addWidget(note, 3, 0, 1, 3);
    return group;
}

QWidget *EffectsDialog::buildPresets()
{
    auto *row = new QWidget(this);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(new QLabel(tr("Preset:"), row));
    m_presets = new QComboBox(row);
    m_presets->setToolTip(tr("Replaces the equalizer, filters, dynamics, distortion, reverb and echo with ready-made settings; you can then adjust them"));
    m_presets->addItem(tr("Choose a preset…"), -1);
    const QStringList names = {tr("Telephone"), tr("Behind a door"), tr("Megaphone"), tr("Cathedral"), tr("Small room")};
    for (int i = 0; i < kEffectPresetCount; ++i)
        m_presets->addItem(names[i], i);
    connect(m_presets, &QComboBox::activated, this, [this](int index) {
        const int preset = m_presets->itemData(index).toInt();
        if (preset < 0)
            return;
        m_jingle.effects = withPreset(m_jingle.effects, static_cast<EffectPreset>(preset));
        loadValues();
        m_presets->setCurrentIndex(0); // the list is a set of actions, not a state
    });
    layout->addWidget(m_presets, 1);
    return row;
}

QWidget *EffectsDialog::buildReverse()
{
    auto *group = new QGroupBox(tr("Reverse"), this);
    auto *layout = new QVBoxLayout(group);
    m_reverse = new QCheckBox(tr("Play the sound backwards"), group);
    m_reverse->setToolTip(tr("Plays from the end to the start. Only for files of up to 3 minutes; the change is heard at the next play"));
    const QString path = m_jingle.path;
    if (path.contains(QStringLiteral("://")) && !path.startsWith(QStringLiteral("file://"))) {
        m_reverse->setEnabled(false);
        m_reverse->setToolTip(tr("Not available for a stream"));
    }
    connect(m_reverse, &QCheckBox::toggled, this, [this](bool on) {
        if (m_loading)
            return;
        m_jingle.effects.reverse = on;
        changed();
    });
    layout->addWidget(m_reverse);
    return group;
}

QWidget *EffectsDialog::buildLoop()
{
    auto *loop = new QGroupBox(tr("Seamless loop"), this);
    auto *loopGrid = new QGridLayout(loop);
    loopGrid->setColumnStretch(1, 1);
    addValueRow(loopGrid, 0, tr("Crossfade:"), &m_jingle.effects.loopFade, 0.0, Effects::kMaxLoopFade, 10,
                [](double v) { return v <= 0.0 ? tr("Off") : tr("%1 s").arg(v, 0, 'f', 1); })
        ->setToolTip(tr("In a looped sound the end fades into the start so the join cannot be heard; each loop is shorter by this time"));
    return loop;
}

QWidget *EffectsDialog::buildVariation()
{
    auto *group = new QGroupBox(tr("Random variation"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    addValueRow(grid, 0, tr("Pitch:"), &m_jingle.effects.varyPitch, 0.0, Effects::kMaxVaryPitch, 10,
                [](double v) { return v <= 0.0 ? tr("Off") : tr("± %1 semitones").arg(v, 0, 'f', 1); })
        ->setToolTip(tr("Each play is slightly higher or lower, for sounds that are repeated such as footsteps or applause"));
    addValueRow(grid, 1, tr("Volume:"), &m_jingle.effects.varyVolume, 0.0, Effects::kMaxVaryVolume, 10,
                [](double v) { return v <= 0.0 ? tr("Off") : tr("± %1 dB").arg(v, 0, 'f', 1); })
        ->setToolTip(tr("Each play is slightly louder or softer"));
    return group;
}

QWidget *EffectsDialog::buildPanAndFades()
{
    auto *group = new QGroupBox(tr("Pan and fades"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    addValueRow(grid, 0, tr("Pan:"), &m_jingle.effects.pan, -100.0, 100.0, 1,
                [](double v) {
                    if (std::lround(v) == 0)
                        return tr("Centre");
                    return v < 0 ? tr("Left %1 %").arg(std::lround(-v)) : tr("Right %1 %").arg(std::lround(v));
                })
        ->setToolTip(tr("Moves the sound to the left or to the right"));
    addValueRow(grid, 4, tr("Stereo width:"), &m_jingle.effects.width, 0.0, Effects::kMaxWidth, 1,
                [](double v) {
                    if (std::lround(v) == 0)
                        return tr("Mono");
                    return std::lround(v) == 100 ? tr("Normal") : tr("%1 %").arg(std::lround(v));
                })
        ->setToolTip(tr("Mono mixes both sides together, to check how the sound is heard on a mono receiver; more than 100 % widens it"));
    auto seconds = [](double v) { return tr("%1 s").arg(v, 0, 'f', 1); };
    addValueRow(grid, 1, tr("Fade in:"), &m_jingle.effects.fadeIn, 0.0, Effects::kMaxFadeSeconds, 10, seconds)
        ->setToolTip(tr("The sound rises from silence when it starts"));
    addValueRow(grid, 2, tr("Fade out:"), &m_jingle.effects.fadeOut, 0.0, Effects::kMaxFadeSeconds, 10, seconds)
        ->setToolTip(tr("The sound falls to silence before its end"));
    m_curve = new QComboBox(group);
    m_curve->addItem(tr("Linear"), static_cast<int>(FadeCurve::Linear));
    m_curve->addItem(tr("Logarithmic"), static_cast<int>(FadeCurve::Logarithmic));
    m_curve->addItem(tr("S-curve"), static_cast<int>(FadeCurve::SCurve));
    connect(m_curve, &QComboBox::currentIndexChanged, this, [this](int) {
        if (m_loading)
            return;
        m_jingle.effects.fadeCurve = static_cast<FadeCurve>(m_curve->currentData().toInt());
        changed();
    });
    grid->addWidget(new QLabel(tr("Curve:")), 3, 0);
    grid->addWidget(m_curve, 3, 1, 1, 2);
    return group;
}

QWidget *EffectsDialog::buildReverb()
{
    auto *group = new QGroupBox(tr("Reverb"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    auto percent = [](double v) { return QStringLiteral("%1 %").arg(std::lround(v)); };
    addValueRow(grid, 0, tr("Amount:"), &m_jingle.effects.reverbMix, 0.0, 100.0, 1, percent)
        ->setToolTip(tr("0 % turns the reverb off"));
    addValueRow(grid, 1, tr("Room size:"), &m_jingle.effects.reverbRoom, 0.0, 100.0, 1, percent);
    addValueRow(grid, 2, tr("Damping:"), &m_jingle.effects.reverbDamping, 0.0, 100.0, 1, percent);
    return group;
}

QWidget *EffectsDialog::buildEcho()
{
    auto *group = new QGroupBox(tr("Echo"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    auto percent = [](double v) { return QStringLiteral("%1 %").arg(std::lround(v)); };
    addValueRow(grid, 0, tr("Amount:"), &m_jingle.effects.echoMix, 0.0, 100.0, 1, percent)
        ->setToolTip(tr("0 % turns the echo off"));
    addValueRow(grid, 1, tr("Echo time:"), &m_jingle.effects.echoTime, Effects::kMinEchoMs, Effects::kMaxEchoMs, 1,
                [](double v) { return tr("%1 ms").arg(std::lround(v)); })
        ->setToolTip(tr("Time between the sound and its echo"));
    addValueRow(grid, 2, tr("Repeats:"), &m_jingle.effects.echoRepeats, 0.0, Effects::kMaxEchoRepeats, 1, percent)
        ->setToolTip(tr("How much of each echo comes back: the more, the longer the echo lasts"));
    return group;
}

QWidget *EffectsDialog::buildDistortion()
{
    auto *group = new QGroupBox(tr("Distortion"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    addValueRow(grid, 0, tr("Drive:"), &m_jingle.effects.distortion, 0.0, 100.0, 1,
                [](double v) { return QStringLiteral("%1 %").arg(std::lround(v)); })
        ->setToolTip(tr("0 % turns the distortion off; the more, the more the sound is saturated"));
    return group;
}

QWidget *EffectsDialog::buildBitCrusher()
{
    auto *group = new QGroupBox(tr("Bit crusher"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    addValueRow(grid, 0, tr("Bit depth:"), &m_jingle.effects.crushBits, Effects::kMinCrushBits, Effects::kFullBits, 1,
                [](double v) { return v >= Effects::kFullBits ? tr("Off") : tr("%1 bits").arg(std::lround(v)); })
        ->setToolTip(tr("Fewer bits make the sound coarser; at the right end the sound is left as it is"));
    addValueRow(grid, 1, tr("Sample rate:"), &m_jingle.effects.crushRate, Effects::kMinCrushRate, Effects::kFullRate, 1,
                [](double v) {
                    if (v >= Effects::kFullRate)
                        return tr("Off");
                    return v >= 1000.0 ? tr("%1 kHz").arg(v / 1000.0, 0, 'f', 1) : tr("%1 Hz").arg(std::lround(v));
                })
        ->setToolTip(tr("A lower rate makes the sound like an old digital device; at the right end the rate is left as it is"));
    return group;
}

QWidget *EffectsDialog::buildCompressor()
{
    auto *group = new QGroupBox(tr("Compressor"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    auto milliseconds = [](double v) { return tr("%1 ms").arg(std::lround(v)); };
    addValueRow(grid, 0, tr("Threshold:"), &m_jingle.effects.compThreshold, Effects::kMinThresholdDb, 0.0, 1,
                [](double v) { return v >= 0.0 ? tr("Off") : formatDb(v); })
        ->setToolTip(tr("Sounds louder than this are lowered; at the right end the compressor is off"));
    addValueRow(grid, 1, tr("Ratio:"), &m_jingle.effects.compRatio, Effects::kMinRatio, Effects::kMaxRatio, 2,
                [](double v) { return tr("%1:1").arg(v, 0, 'f', 1); })
        ->setToolTip(tr("How strongly the sound above the threshold is lowered"));
    addValueRow(grid, 2, tr("Attack:"), &m_jingle.effects.compAttack, Effects::kMinAttackMs, Effects::kMaxAttackMs, 1,
                milliseconds)
        ->setToolTip(tr("How fast the sound is lowered when it gets loud"));
    addValueRow(grid, 3, tr("Release:"), &m_jingle.effects.compRelease, Effects::kMinReleaseMs, Effects::kMaxReleaseMs,
                1, milliseconds)
        ->setToolTip(tr("How fast the sound comes back when it gets softer"));
    addValueRow(grid, 4, tr("Make-up gain:"), &m_jingle.effects.compMakeup, 0.0, Effects::kMaxMakeupDb, 2, formatDb)
        ->setToolTip(tr("Raises the whole sound after it was compressed"));
    return group;
}

QWidget *EffectsDialog::buildLimiter()
{
    auto *group = new QGroupBox(tr("Limiter"), this);
    auto *grid = new QGridLayout(group);
    grid->setColumnStretch(1, 1);
    addValueRow(grid, 0, tr("Ceiling:"), &m_jingle.effects.limitCeiling, Effects::kMinCeilingDb, 0.0, 2,
                [](double v) { return v >= 0.0 ? tr("Off") : formatDb(v); })
        ->setToolTip(tr("Nothing goes above this level; at the right end the limiter is off"));
    return group;
}

void EffectsDialog::loadValues()
{
    m_loading = true;
    m_volume->setValue(m_percent ? std::clamp(static_cast<int>(std::lround(gainFromDb(m_jingle.gainDb) * 100.0)),
                                              kMinPercent, kMaxPercent)
                                 : static_cast<int>(std::lround(m_jingle.gainDb * kSteps)));
    for (int band = 0; band < Effects::kBands; ++band)
        m_bands[band]->setValue(static_cast<int>(std::lround(m_jingle.effects.eq[band] * kSteps)));
    for (const ValueRow &row : m_rows)
        row.slider->setValue(row.toSlider ? row.toSlider(*row.value)
                                          : static_cast<int>(std::lround(*row.value * row.steps)));
    m_curve->setCurrentIndex(std::max(0, m_curve->findData(static_cast<int>(m_jingle.effects.fadeCurve))));
    m_reverse->setChecked(m_jingle.effects.reverse);
    m_loading = false;
    changed();
}

void EffectsDialog::changed()
{
    m_volumeLabel->setText(m_percent ? formatPercent(m_jingle.gainDb) : formatDb(m_jingle.gainDb));
    for (int band = 0; band < Effects::kBands; ++band)
        m_bandLabels[band]->setText(formatDb(m_jingle.effects.eq[band]));
    for (const ValueRow &row : m_rows)
        row.label->setText(row.format(*row.value));
    if (!m_loading && m_preview)
        m_preview(m_jingle);
}

} // namespace ojp
