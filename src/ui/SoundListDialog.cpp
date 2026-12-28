// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "SoundListDialog.h"

#include "MainWindowSupport.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace ojp {

SoundListDialog::SoundListDialog(const Jingle &jingle, QWidget *parent)
    : QDialog(parent)
    , m_jingle(jingle)
{
    setWindowTitle(tr("Sounds of “%1”").arg(jingle.caption()));
    auto *layout = new QVBoxLayout(this);
    auto *intro = new QLabel(tr("A button can hold several sounds. Its volume, effects and outputs are for all of "
                                "them; the start, the end, the repeated part and the markers belong to the first."),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto *row = new QHBoxLayout;
    m_list = new QListWidget(this);
    m_list->setDragDropMode(QAbstractItemView::InternalMove);
    m_list->setMinimumSize(380, 200);
    row->addWidget(m_list, 1);
    auto *side = new QVBoxLayout;
    auto button = [&](const QString &text, auto action) {
        auto *b = new QPushButton(text, this);
        b->setAutoDefault(false);
        connect(b, &QPushButton::clicked, this, action);
        side->addWidget(b);
        return b;
    };
    button(tr("Add…"), [this] { chooseFiles(); });
    m_remove = button(tr("Remove"), [this] {
        delete m_list->takeItem(m_list->currentRow());
        updateFields();
    });
    m_up = button(tr("Move up"), [this] { moveCurrent(-1); });
    m_down = button(tr("Move down"), [this] { moveCurrent(1); });
    side->addStretch(1);
    row->addLayout(side);
    layout->addLayout(row);

    auto *form = new QFormLayout;
    m_mode = new QComboBox(this);
    m_mode->addItem(tr("Plays them all, one after the other"));
    m_mode->addItem(tr("Plays one of them, drawn at random"));
    m_mode->setCurrentIndex(jingle.listMode == Jingle::ListMode::Random ? 1 : 0);
    form->addRow(tr("A press:"), m_mode);
    m_crossfade = new QDoubleSpinBox(this);
    m_crossfade->setRange(0.0, Jingle::kMaxCrossfade);
    m_crossfade->setDecimals(1);
    m_crossfade->setSingleStep(0.5);
    m_crossfade->setSuffix(tr(" s"));
    m_crossfade->setSpecialValueText(tr("None"));
    m_crossfade->setValue(jingle.crossfade);
    m_crossfade->setToolTip(tr("How long the end of a sound and the beginning of the next one overlap. Never more than half of a sound."));
    form->addRow(tr("Crossfade:"), m_crossfade);
    layout->addLayout(form);

    m_firstChanged = new QLabel(tr("Another sound is now the first: the start, the end, the repeated part and the "
                                   "markers of the button will be cleared."),
                                this);
    m_firstChanged->setWordWrap(true);
    layout->addWidget(m_firstChanged);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_ok = buttons->button(QDialogButtonBox::Ok);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    for (const QString &path : jingle.paths())
        addFile(path);
    m_list->setCurrentRow(0);
    connect(m_list, &QListWidget::currentRowChanged, this, &SoundListDialog::updateFields);
    connect(m_mode, &QComboBox::currentIndexChanged, this, &SoundListDialog::updateFields);
    connect(m_list->model(), &QAbstractItemModel::rowsMoved, this, &SoundListDialog::updateFields);
    updateFields();
}

void SoundListDialog::addFile(const QString &path)
{
    auto *item = new QListWidgetItem(QFileInfo(path).fileName(), m_list);
    item->setData(Qt::UserRole, path);
    item->setToolTip(QDir::toNativeSeparators(path));
}

void SoundListDialog::addFiles(const QStringList &files)
{
    for (const QString &file : files)
        addFile(QDir::cleanPath(file));
    updateFields();
}

void SoundListDialog::chooseFiles()
{
    const QFileInfo first(m_jingle.path);
    addFiles(QFileDialog::getOpenFileNames(this, tr("Add sounds"), first.absoluteDir().exists() ? first.absolutePath() : QString(),
                                           window_support::audioFileFilter()));
}

void SoundListDialog::moveCurrent(int by)
{
    const int from = m_list->currentRow();
    const int to = from + by;
    if (from < 0 || to < 0 || to >= m_list->count())
        return;
    m_list->insertItem(to, m_list->takeItem(from));
    m_list->setCurrentRow(to);
    updateFields();
}

void SoundListDialog::updateFields()
{
    const int current = m_list->currentRow();
    const int count = m_list->count();
    m_remove->setEnabled(current >= 0 && count > 1);
    m_up->setEnabled(current > 0);
    m_down->setEnabled(current >= 0 && current < count - 1);
    m_mode->setEnabled(count > 1);
    m_crossfade->setEnabled(count > 1 && m_mode->currentIndex() == 0);
    const bool positions = m_jingle.startSeconds > 0.0 || m_jingle.endSeconds > 0.0 || m_jingle.offsetSeconds > 0.0
                           || m_jingle.loopTo > m_jingle.loopFrom || !m_jingle.markers.isEmpty();
    m_firstChanged->setVisible(positions && count > 0 && m_list->item(0)->data(Qt::UserRole).toString() != m_jingle.path);
}

Jingle SoundListDialog::result() const
{
    // What is known about each file goes with it.
    auto trackFor = [this](const QString &path) {
        if (path == m_jingle.path)
            return Jingle::Track{path, m_jingle.loudness, m_jingle.loudnessPath, m_jingle.fingerprint};
        for (const Jingle::Track &track : m_jingle.tracks) {
            if (track.path == path)
                return track;
        }
        return Jingle::Track{path, 0.0, QString(), QString()};
    };
    QVector<Jingle::Track> tracks;
    for (int row = 0; row < m_list->count(); ++row)
        tracks.append(trackFor(m_list->item(row)->data(Qt::UserRole).toString()));
    if (tracks.isEmpty())
        return m_jingle;

    Jingle jingle = m_jingle;
    jingle.tracks = tracks;
    if (tracks.first().path != m_jingle.path)
        jingle = jingle.forTrack(1); // takes the file and drops the positions
    jingle.tracks = tracks.mid(1);
    jingle.listMode = m_mode->currentIndex() == 1 ? Jingle::ListMode::Random : Jingle::ListMode::InOrder;
    jingle.crossfade = m_crossfade->value();
    if (!jingle.hasList()) {
        jingle.listMode = Jingle::ListMode::InOrder;
        jingle.crossfade = 0.0;
    }
    return jingle;
}

} // namespace ojp
