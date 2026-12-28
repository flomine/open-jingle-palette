// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MidiDialog.h"

#include "app/MidiInput.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace ojp {

MidiDialog::MidiDialog(MidiInput &input, const MidiMap &map, bool programChangesPalette, int buttonCount,
                       QWidget *parent)
    : QDialog(parent)
    , m_input(input)
    , m_map(map)
    , m_buttonCount(buttonCount)
{
    setWindowTitle(tr("MIDI control"));
    auto *layout = new QVBoxLayout(this);

    auto *portRow = new QHBoxLayout;
    portRow->addWidget(new QLabel(tr("MIDI input:"), this));
    m_port = new QComboBox(this);
    m_port->addItem(tr("None"), QString());
    const QStringList ports = MidiInput::ports();
    for (const QString &port : ports)
        m_port->addItem(port, port);
    if (!input.portName().isEmpty() && m_port->findData(input.portName()) < 0)
        m_port->addItem(input.portName(), input.portName());
    m_port->setCurrentIndex(std::max(0, m_port->findData(input.portName())));
    connect(m_port, &QComboBox::currentIndexChanged, this, &MidiDialog::choosePort);
    portRow->addWidget(m_port, 1);
    layout->addLayout(portRow);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    m_table = new QTableWidget(0, 2, this);
    m_table->setHorizontalHeaderLabels({tr("Action"), tr("MIDI message")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->hide();
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this] { setLearning(true); });
    layout->addWidget(m_table, 1);

    auto *actions = new QHBoxLayout;
    m_learn = new QPushButton(tr("Learn"), this);
    m_learn->setCheckable(true);
    m_learn->setToolTip(tr("Select an action, click Learn, then press a key, pad or button of the MIDI device"));
    connect(m_learn, &QPushButton::toggled, this, &MidiDialog::setLearning);
    auto *clear = new QPushButton(tr("Clear"), this);
    connect(clear, &QPushButton::clicked, this, [this] {
        const int row = m_table->currentRow();
        if (row < 0)
            return;
        m_map.unbind(m_table->item(row, 0)->data(Qt::UserRole).toString());
        refreshTable();
    });
    auto *clearAll = new QPushButton(tr("Clear all"), this);
    connect(clearAll, &QPushButton::clicked, this, [this] {
        m_map.clear();
        refreshTable();
    });
    actions->addWidget(m_learn);
    actions->addWidget(clear);
    actions->addStretch(1);
    actions->addWidget(clearAll);
    layout->addLayout(actions);

    m_programChange = new QCheckBox(tr("Program change messages select the palette (program 1 = first palette)"),
                                    this);
    m_programChange->setChecked(programChangesPalette);
    layout->addWidget(m_programChange);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(&m_input, &MidiInput::messageReceived, this, &MidiDialog::onMessage);
    refreshTable();
    m_status->setText(m_input.isOpen() ? tr("Listening to %1.").arg(m_input.portName())
                                       : tr("Choose the MIDI input of your controller."));
    resize(520, 600);
}

bool MidiDialog::programChangesPalette() const
{
    return m_programChange->isChecked();
}

QString MidiDialog::actionLabel(const QString &action)
{
    if (action.startsWith(QLatin1String("button:")))
        return tr("Button %1").arg(action.mid(7));
    if (action.startsWith(QLatin1String("hot:")))
        return tr("Hot jingle H%1").arg(action.mid(4));
    if (action == QLatin1String("stop-all"))
        return tr("Stop all");
    if (action == QLatin1String("next-palette"))
        return tr("Next palette");
    if (action == QLatin1String("previous-palette"))
        return tr("Previous palette");
    if (action == QLatin1String("auto-mix"))
        return tr("Auto mix on/off");
    if (action == QLatin1String("auto-repeat"))
        return tr("Auto repeat on/off");
    if (action == QLatin1String("touch-play"))
        return tr("Touch play on/off");
    if (action == QLatin1String("assign"))
        return tr("Assign mode");
    if (action == QLatin1String("cue-go"))
        return tr("Cue list: GO");
    if (action == QLatin1String("cue-undo"))
        return tr("Cue list: undo GO");
    if (action == QLatin1String("cue-back"))
        return tr("Cue list: back");
    if (action == QLatin1String("cue-forward"))
        return tr("Cue list: forward");
    if (action == QLatin1String("player-pause"))
        return tr("Music player: play / pause");
    if (action == QLatin1String("fade-all"))
        return tr("Fade all");
    if (action == QLatin1String("time-announce"))
        return tr("Time announce on/off");
    return action;
}

void MidiDialog::refreshTable()
{
    const int current = m_table->currentRow();
    const QStringList actions = MidiMap::allActions(m_buttonCount);
    m_table->setRowCount(actions.size());
    for (int row = 0; row < actions.size(); ++row) {
        auto *action = new QTableWidgetItem(actionLabel(actions[row]));
        action->setData(Qt::UserRole, actions[row]);
        m_table->setItem(row, 0, action);
        const MidiMap::Binding *binding = m_map.bindingFor(actions[row]);
        m_table->setItem(row, 1, new QTableWidgetItem(binding ? MidiMap::describe(*binding) : QString()));
    }
    m_table->setCurrentCell(std::max(0, current), 0);
}

void MidiDialog::choosePort(int index)
{
    QString error;
    if (!m_input.open(m_port->itemData(index).toString(), &error))
        m_status->setText(error);
    else
        m_status->setText(m_input.isOpen() ? tr("Listening to %1.").arg(m_input.portName()) : QString());
}

void MidiDialog::setLearning(bool on)
{
    m_learning = on && m_table->currentRow() >= 0;
    {
        const QSignalBlocker blocker(m_learn);
        m_learn->setChecked(m_learning);
    }
    if (m_learning) {
        m_status->setText(m_input.isOpen()
                              ? tr("Press a key, pad or button for “%1”…")
                                    .arg(m_table->item(m_table->currentRow(), 0)->text())
                              : tr("Choose a MIDI input first."));
    }
}

void MidiDialog::onMessage(const MidiMessage &message)
{
    if (!m_learning) {
        m_status->setText(tr("Received: %1").arg(message.describe()));
        return;
    }
    if (message.kind == MidiMessage::Kind::Program || !message.pressed)
        return; // learn on presses only
    const int row = m_table->currentRow();
    m_map.bind(message, m_table->item(row, 0)->data(Qt::UserRole).toString());
    setLearning(false);
    refreshTable();
    m_status->setText(tr("Learned: %1").arg(message.describe()));
    // Move on to the next action, to learn a whole row of pads quickly.
    if (row + 1 < m_table->rowCount())
        m_table->setCurrentCell(row + 1, 0);
}

} // namespace ojp
