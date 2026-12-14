// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "History.h"

namespace ojp {

void History::reset(const QByteArray &state)
{
    m_states.clear();
    m_states.append(state);
    m_index = 0;
    m_lastMs = 0;
}

bool History::record(const QByteArray &state, qint64 nowMs)
{
    if (m_index < 0) {
        reset(state);
        return false;
    }
    if (state == m_states[m_index])
        return false;
    // A new change cancels what could have been redone.
    m_states.resize(m_index + 1);
    const bool merge = m_index > 0 && nowMs - m_lastMs < m_mergeMs;
    if (merge) {
        m_states[m_index] = state; // the first state of the burst stays as it was
    } else {
        m_states.append(state);
        ++m_index;
        if (m_states.size() > m_limit + 1) {
            m_states.removeFirst();
            --m_index;
        }
    }
    m_lastMs = nowMs;
    return true;
}

QByteArray History::undo()
{
    if (!canUndo())
        return {};
    return m_states[--m_index];
}

QByteArray History::redo()
{
    if (!canRedo())
        return {};
    return m_states[++m_index];
}

} // namespace ojp
