// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QString>

namespace ojp {

// The play / pause key of a keyboard, for the music of another program: the
// music player of the computer (Spotify, VLC, a web browser...).
//
// On Linux the players are asked through D-Bus (MPRIS), on Windows the media key
// is sent. macOS offers no supported way.
class MediaPlayer {
public:
    static bool isSupported();
    // Pauses the player that is playing, or resumes. Returns false when there is
    // no player to talk to.
    bool playPause();
    // After playPause() returned false: there are players, but the system does not let
    // the program talk to them.
    bool refused() const { return m_refused; }

private:
    bool m_refused = false;
    QString m_paused; // the player to resume
};

} // namespace ojp
