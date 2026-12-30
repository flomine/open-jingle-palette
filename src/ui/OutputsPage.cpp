// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "OutputsPage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>

namespace ojp {

namespace {
enum Column { ColName, ColDevice, ColChannels, ColLimiter, ColDelay, ColFallback };
}

OutputsPage::OutputsPage(const OutputSetups &outputs, const QString &backupDevice,
                         const std::vector<Engine::PlaybackDevice> &devices, QWidget *parent)
    : QWidget(parent)
    , m_outputs(outputs)
    , m_devices(devices)
    , m_rows(Engine::kBuses)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *help = new QLabel(tr("An output is a pair of channels of a sound card: the monitors of the studio, a loudspeaker "
                               "backstage, the headphones... The menu of a button, of a group and of a cue says which "
                               "outputs its sounds go to."),
                            this);
    help->setWordWrap(true);
    layout->addWidget(help);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(4);
    grid->addWidget(new QLabel(tr("Name"), this), 0, 1 + ColName);
    grid->addWidget(new QLabel(tr("Sound card"), this), 0, 1 + ColDevice);
    grid->addWidget(new QLabel(tr("Channels"), this), 0, 1 + ColChannels);
    grid->addWidget(new QLabel(tr("Limiter"), this), 0, 1 + ColLimiter);
    auto *delayTitle = new QLabel(tr("Delay"), this);
    delayTitle->setToolTip(tr("Holds an output back, so that it is heard together with a later one"));
    grid->addWidget(delayTitle, 0, 1 + ColDelay);
    auto *fallbackTitle = new QLabel(tr("Main if missing"), this);
    fallbackTitle->setToolTip(tr("When the sound card is unplugged, the sounds of this output go to the main one"));
    grid->addWidget(fallbackTitle, 0, 1 + ColFallback);
    for (int i = 0; i < Engine::kBuses; ++i) {
        const OutputSetup &setup = outputs[static_cast<size_t>(i)];
        Row &row = m_rows[i];
        const bool main = i == Engine::kMainOutput;
        const bool preListen = i == Engine::kPreListen;
        grid->addWidget(new QLabel(preListen ? QStringLiteral("🎧") : QString::number(i + 1), this), i + 1, 0);
        row.name = new QLineEdit(setup.name, this);
        row.name->setPlaceholderText(main ? tr("Main output") : preListen ? tr("Pre-listen") : tr("Output %1").arg(i + 1));
        row.name->setMinimumWidth(160); // "Telephone on stage" and the like
        grid->addWidget(row.name, i + 1, 1 + ColName);
        if (main) {
            grid->addWidget(new QLabel(tr("See the Audio tab"), this), i + 1, 1 + ColDevice);
        } else {
            row.device = new QComboBox(this);
            row.device->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            row.device->setMinimumContentsLength(20);
            fillDevices(row.device, tr("Not used"), setup.device);
            grid->addWidget(row.device, i + 1, 1 + ColDevice);
            connect(row.device, &QComboBox::currentIndexChanged, this, [this, i] {
                fillChannels(m_rows[i].channels, m_rows[i].device->currentData().toString(), 0);
                updateRow(i);
            });
        }
        row.channels = new QComboBox(this);
        fillChannels(row.channels, setup.device, setup.firstChannel);
        grid->addWidget(row.channels, i + 1, 1 + ColChannels);
        row.ceiling = new QDoubleSpinBox(this);
        row.ceiling->setRange(-24.0, 0.0);
        row.ceiling->setDecimals(1);
        row.ceiling->setSingleStep(0.5);
        row.ceiling->setSuffix(tr(" dB"));
        row.ceiling->setValue(setup.ceilingDb);
        row.ceiling->setToolTip(tr("No sound leaves this output above this level. 0 dB turns the limiter off."));
        grid->addWidget(row.ceiling, i + 1, 1 + ColLimiter);
        row.delay = new QSpinBox(this);
        row.delay->setObjectName(QStringLiteral("delay%1").arg(i));
        row.delay->setRange(0, Engine::kMaxDelayMs);
        row.delay->setSingleStep(10);
        row.delay->setSuffix(tr(" ms"));
        row.delay->setValue(setup.delayMs);
        row.delay->setToolTip(delayTitle->toolTip());
        grid->addWidget(row.delay, i + 1, 1 + ColDelay);
        if (!main && !preListen) {
            row.fallback = new QCheckBox(this);
            row.fallback->setChecked(setup.fallback);
            row.fallback->setToolTip(fallbackTitle->toolTip());
            grid->addWidget(row.fallback, i + 1, 1 + ColFallback, Qt::AlignHCenter);
        }
        updateRow(i);
    }
    grid->setColumnStretch(1 + ColDevice, 1);
    layout->addLayout(grid);

    auto *form = new QFormLayout;
    m_backup = new QComboBox(this);
    fillDevices(m_backup, tr("System default"), backupDevice);
    m_backup->setToolTip(tr("Used when the sound card of the main output is unplugged, until it is back"));
    form->addRow(tr("Backup of the main output:"), m_backup);
    layout->addLayout(form);
    setMainDevice(outputs[Engine::kMainOutput].device);
}

int OutputsPage::channelsOf(const QString &device) const
{
    for (const Engine::PlaybackDevice &known : m_devices) {
        if (QString::fromStdString(known.name) == device)
            return known.channels;
    }
    return 2;
}

void OutputsPage::fillDevices(QComboBox *combo, const QString &firstItem, const QString &current) const
{
    combo->addItem(firstItem, QString());
    for (const Engine::PlaybackDevice &known : m_devices) {
        const QString device = QString::fromStdString(known.name);
        combo->addItem(device, device);
    }
    int index = combo->findData(current);
    if (index < 0 && !current.isEmpty()) {
        combo->addItem(tr("%1 (not connected)").arg(current), current);
        index = combo->count() - 1;
    }
    combo->setCurrentIndex(std::max(0, index));
}

void OutputsPage::fillChannels(QComboBox *combo, const QString &device, int firstChannel) const
{
    combo->clear();
    // A card that is not connected keeps the channels that were chosen.
    const int channels = std::max(channelsOf(device), firstChannel + 2);
    for (int first = 0; first + 2 <= channels; first += 2)
        combo->addItem(QStringLiteral("%1-%2").arg(first + 1).arg(first + 2), first);
    combo->setCurrentIndex(std::max(0, combo->findData(firstChannel)));
}

void OutputsPage::updateRow(int output)
{
    const Row &row = m_rows[output];
    const bool used = !row.device || !row.device->currentData().toString().isEmpty();
    row.channels->setEnabled(used && row.channels->count() > 1);
    row.ceiling->setEnabled(used);
    row.delay->setEnabled(used);
    if (row.fallback)
        row.fallback->setEnabled(used);
}

void OutputsPage::setMainDevice(const QString &device)
{
    const int first = device == m_outputs[Engine::kMainOutput].device ? m_outputs[Engine::kMainOutput].firstChannel : 0;
    m_mainDevice = device;
    fillChannels(m_rows[Engine::kMainOutput].channels, device, first);
    updateRow(Engine::kMainOutput);
}

OutputSetups OutputsPage::values() const
{
    OutputSetups outputs = m_outputs;
    for (int i = 0; i < Engine::kBuses; ++i) {
        const Row &row = m_rows[i];
        OutputSetup &setup = outputs[static_cast<size_t>(i)];
        setup.name = row.name->text().trimmed();
        setup.device = row.device ? row.device->currentData().toString() : m_mainDevice;
        setup.firstChannel = row.channels->currentData().toInt();
        setup.ceilingDb = row.ceiling->value();
        setup.delayMs = row.delay->value();
        if (row.fallback)
            setup.fallback = row.fallback->isChecked();
    }
    return outputs;
}

QString OutputsPage::backupDevice() const
{
    return m_backup->currentData().toString();
}

} // namespace ojp
