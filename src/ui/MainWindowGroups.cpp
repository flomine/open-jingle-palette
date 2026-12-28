// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/Log.h"
#include "DisplayPanel.h"
#include "GroupRoleDialog.h"
#include "OutputMenu.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QCheckBox>
#include <QComboBox>
#include <QCursor>
#include <QDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <functional>

namespace ojp {

void MainWindow::setGroup(int slot, const QString &groupId)
{
    if (refuseIfLocked())
        return;
    Jingle &jingle = jingleAt(slot);
    if (jingle.groupId == groupId)
        return;
    if (groupId.isEmpty()) {
        jingle.leaveGroup();
    } else {
        // Joining another group starts again with the plain role.
        jingle.leaveGroup();
        jingle.groupId = groupId;
    }
    paletteChanged();
}

void MainWindow::newGroupFor(int slot)
{
    if (refuseIfLocked())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New group"), tr("Name of the new group:"),
                                               QLineEdit::Normal, m_library.uniqueGroupName(tr("Group")), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    setGroup(slot, m_library.addGroup(name).id);
}

void MainWindow::editGroupRole(int slot)
{
    if (refuseIfLocked())
        return;
    const Jingle &jingle = jingleAt(slot);
    const Group *group = m_library.findGroup(jingle.groupId);
    if (!group)
        return;
    GroupRoleDialog dialog(jingle, group->name, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const Jingle edited = dialog.result();
    Jingle &target = jingleAt(slot);
    target.groupAction = edited.groupAction;
    target.groupDelay = edited.groupDelay;
    target.groupGainDb = edited.groupGainDb;
    target.groupFade = edited.groupFade;
    paletteChanged();
}

QWidget *MainWindow::buildGroupsTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *help = new QLabel(tr("A group links buttons, even from other palettes or the hot jingles: pressing one that "
                               "plays starts them all, each after its own delay. Add a button to a group from its "
                               "menu."),
                            page);
    help->setWordWrap(true);
    layout->addWidget(help);
    m_groupList = new QListWidget(page);
    m_groupList->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_groupList, 1);
    auto *actions = new QGridLayout;
    auto add = [&](const QString &text, const QString &tip, int row, int column, std::function<void()> action) {
        auto *button = new QPushButton(text, page);
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QPushButton::clicked, this, std::move(action));
        actions->addWidget(button, row, column);
    };
    add(tr("Start"), tr("Start the selected group"), 0, 0, [this] {
        if (const QString id = selectedGroup(); !id.isEmpty())
            m_player.startGroup(id);
    });
    add(tr("Stop"), tr("Stop the selected group, with the sounds still waiting"), 0, 1, [this] {
        if (const QString id = selectedGroup(); !id.isEmpty())
            m_player.stopGroup(id);
    });
    add(tr("New"), tr("Create an empty group"), 1, 0, [this] { newGroup(); });
    add(tr("Rename"), tr("Rename the selected group"), 1, 1, [this] { renameGroup(); });
    add(tr("Delete"), tr("Delete the selected group; its buttons stay where they are"), 2, 0, [this] { deleteGroup(); });
    m_groupOutputs = new QPushButton(tr("Outputs…"), page);
    m_groupOutputs->setToolTip(tr("The outputs the sounds of the selected group go to when it is started"));
    m_groupOutputs->setFocusPolicy(Qt::NoFocus);
    connect(m_groupOutputs, &QPushButton::clicked, this, &MainWindow::editGroupOutputs);
    actions->addWidget(m_groupOutputs, 2, 1);
    layout->addLayout(actions);
    refreshGroupList();
    return page;
}

QString MainWindow::selectedGroup() const
{
    const QListWidgetItem *item = m_groupList ? m_groupList->currentItem() : nullptr;
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void MainWindow::refreshGroupList()
{
    if (!m_groupList)
        return;
    const QString selected = selectedGroup();
    const QSignalBlocker blocker(m_groupList);
    m_groupList->clear();
    for (const Group &group : std::as_const(m_library.groups)) {
        QString text = tr("%1 (%n button(s))", nullptr, m_library.memberCount(group.id)).arg(group.name);
        if (group.outputs)
            text += QStringLiteral(" → ") + outputNumbers(group.outputs);
        auto *item = new QListWidgetItem(text, m_groupList);
        item->setData(Qt::UserRole, group.id);
        if (group.id == selected)
            m_groupList->setCurrentItem(item);
    }
}

void MainWindow::newGroup()
{
    if (refuseIfLocked())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New group"), tr("Name of the new group:"),
                                               QLineEdit::Normal, m_library.uniqueGroupName(tr("Group")), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    m_library.addGroup(name);
    refreshGroupList();
    scheduleSave();
}

void MainWindow::renameGroup()
{
    if (refuseIfLocked())
        return;
    const QString id = selectedGroup();
    const int index = m_library.indexOfGroup(id);
    if (index < 0)
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Rename the group"), tr("New name:"), QLineEdit::Normal,
                                               m_library.groups[index].name, &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    m_library.groups[index].name.clear(); // so that its own name does not count as taken
    m_library.groups[index].name = m_library.uniqueGroupName(name);
    paletteChanged();
}

void MainWindow::editGroupOutputs()
{
    if (refuseIfLocked())
        return;
    const QString id = selectedGroup();
    const Group *group = m_library.findGroup(id);
    if (!group) {
        showMessage(tr("Select a group first."));
        return;
    }
    QMenu menu(this);
    fillOutputMenu(&menu, group->outputs, outputChoices(), tr("Those of the buttons"), [this, id](OutputMask mask) {
        const int index = m_library.indexOfGroup(id);
        if (index < 0)
            return;
        m_library.groups[index].outputs = mask;
        paletteChanged();
        refreshGroupList();
    });
    menu.exec(QCursor::pos());
}

void MainWindow::deleteGroup()
{
    if (refuseIfLocked())
        return;
    const QString id = selectedGroup();
    const Group *group = m_library.findGroup(id);
    if (!group)
        return;
    if (QMessageBox::question(this, windowTitle(), tr("Delete the group “%1”? Its buttons are kept.").arg(group->name))
        != QMessageBox::Yes)
        return;
    m_player.stopGroup(id);
    m_library.removeGroup(id);
    paletteChanged();
}

} // namespace ojp
