// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QByteArray>
#include <QVector>

namespace ojp {

// The successive states of the show, for undo and redo. Each state is the
// serialised library. Changes that follow each other very quickly (dragging a
// slider) are merged into one step.
class History {
public:
    explicit History(int limit = 100, qint64 mergeMs = 800)
        : m_limit(limit)
        , m_mergeMs(mergeMs)
    {
    }

    // Forgets everything and starts from this state.
    void reset(const QByteArray &state);
    // Notes the state after a change; false if nothing changed. `nowMs` is any
    // increasing clock.
    bool record(const QByteArray &state, qint64 nowMs);
    bool canUndo() const { return m_index > 0; }
    bool canRedo() const { return m_index + 1 < m_states.size(); }
    // The previous / next state, or an empty array if there is none.
    QByteArray undo();
    QByteArray redo();
    int size() const { return static_cast<int>(m_states.size()); }

private:
    QVector<QByteArray> m_states;
    int m_index = -1;
    int m_limit;
    qint64 m_mergeMs;
    qint64 m_lastMs = 0;
};

} // namespace ojp
