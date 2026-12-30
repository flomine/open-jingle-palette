# Roadmap

English | [Français](ROADMAP.fr.md) | [Español](ROADMAP.es.md) | [Português (Brasil)](ROADMAP.pt.md)

This roadmap describes where Open Jingle Palette is heading. It is meant both for
radio studios and for theatre companies, who need to run the sound of a show from
a cue list with no room for mistakes.

Versions follow [semantic versioning](https://semver.org): a minor version (1.x)
adds features and always opens files made by earlier 1.x versions; a patch version
(1.x.y) only fixes bugs; 2.0 will only come if a change breaks compatibility.

Status: ✅ done · 🚧 in progress · ⬜ planned

---

## 1.0 — First public release

The full feature set of Jingle Palette 4.4.5, plus the additions below, tested on
real hardware. Pre-releases are published as `1.0.0-beta.N`.

### Already in the code ✅

- Palettes of 30 buttons, palette list, import of Jingle Palette `palette.ini` files
- Auto mix, auto repeat, touch play; loop, pause and resume
- Per-button play mode and no-stop protection
- Per-button start position
- Per-button effects: volume, 7-band equalizer, reverb, tempo, pitch and rate
- Custom colours and labels, label font and size settings
- Hot jingles (one or two rows always visible)
- Time announce, network streams
- Display with countdown and end warning, clock, date, week; stereo peak meter
- Auxiliary output for a streaming encoder
- MIDI control with learning
- Update check, English and French interface
- Builds for Linux (AppImage) and Windows, published on every `v*` tag

---

## 1.1 — Flexible grid and button editing

Palettes are no longer limited to 30 buttons, and buttons can be reorganised freely.

### Variable grid

- [x] Number of rows per palette, from 1 to 12, with **+ row** and **− row** buttons
      and the same commands in the grid's right-click menu
- [x] Insert or delete a row at any position; the following rows move with it
- [x] Number of columns per palette (for example 4, 6 or 8), for touch screens and
      small laptops
- [x] **Safety:** a row or column holding at least one assigned sound cannot be
      deleted. The program names the buttons in the way ("Row 4: buttons 19 and 22
      are assigned") and offers to move them to free buttons first
- [x] Old palettes open as 5 rows of 6 buttons; the palette file keeps a format
      version so that older files are always readable
- [x] MIDI learning and keyboard shortcuts cover the extra buttons

### Copy, paste and move

- [x] Copy and paste a button with all its settings (sound, label, colour, volume,
      effects, start, play mode): right-click menu and Ctrl+C / Ctrl+V
- [x] Paste into another palette or into the hot jingles
- [x] Drag and drop to move a button (swaps with the target), Ctrl+drag to copy. A plain
      press plays at once, so the drag starts with **Shift** (move) or **Ctrl** (copy) held
- [x] **Paste settings only:** apply volume, effects and colour of one button to
      others without changing their sounds
- [x] **Safety:** pasting over an assigned button asks for confirmation; nothing can
      be changed while the button is on air or while show mode is on (see 1.8)
- [x] Undo for these operations (see 1.8)

### Interface

- [x] **Light colour scheme** next to the dark one, chosen in the settings and applied
      at once
- [x] **Corner indicators as icons** instead of letters, on dark discs, and ink chosen for
      its contrast with the colour of each button
- [x] **Side panel on the left or on the right**, chosen in the settings
- [x] A more polished interface: section titles, fields, sliders, menus, tooltips and
      scroll bars

---

## 1.2 — Projects

A show becomes a self-contained project that can be moved to another computer.

- [x] **Project file** per show, holding its palettes, hot jingles, cue lists and
      settings
- [x] **Sound root folder** per project: sounds inside it are stored with paths
      relative to it, so the whole project can move (USB stick, another PC, another
      operating system)
- [x] Recent projects list; open the last project at start-up
- [x] **Relink missing files:** a window lists the sounds that cannot be found and
      searches a chosen folder for them, by name, then by size and content
      fingerprint to tell apart files with the same name; one choice can relink all
      the files of a moved folder at once
- [x] **Collect project:** copy every sound used by the project into its folder, to
      carry a complete show in one folder
- [x] Import the current palettes into a first project (migration from 1.1)

---

## 1.3 — Sound editing

Precise control over how each sound starts and ends.

- [x] **Waveform editor** for each button, with zoom and playback cursor
- [x] **Trim:** in and out points (cut the beginning and/or the end)
- [x] **Offset:** start a little later than the in point, kept separate from the
      trim so that loops still use the trimmed region
- [x] **Fade in and fade out** per button, with a choice of curve (linear,
      logarithmic, S-curve)
- [x] **Volume slider on each button**, locked by default; right-click locks or
      unlocks it, and a padlock shows its state; a locked slider ignores the mouse
      and the wheel
- [x] **Loudness normalisation** (EBU R128) per button or for a whole palette, so
      that all sounds start at the same level
- [x] Pan (left / right)
- [x] Interface in **Italian, Spanish, German, Greek and Hungarian**, besides English and French
- [x] Preview inside the editor on the pre-listen output (see 1.9)

---

## 1.4 — Linked sounds

One press starts a whole sequence of sounds.

- [x] **Groups:** link two or more buttons; pressing any of them (or a group button)
      starts all of them
- [x] Each member has its own **delay**, volume and effects (for example: thunder,
      rain 2 s later, a door slam at 5 s)
- [x] **Actions on other sounds:** a group step can stop a sound, fade it to a given
      level (an ambience down to −12 dB), fade it out, or restart it
- [x] Stopping a group stops all its pending and playing members
- [x] Linked buttons show a badge with the group name
- [x] Groups can include hot jingles and sounds of other palettes of the project
- [x] **Ducking:** while this sound plays, the other sounds (all, those of its palette, or
      the members of a chosen group) are lowered by a set amount and come back afterwards
      (a voice over a music bed)

### Diagnostics

To make problems easier to report and to fix.

- [x] **Log file** (`openjp.log`) in the data folder of the program, renewed at each start
      with the last few runs kept: version, system, Qt and FFmpeg versions, audio and MIDI
      devices, then the useful events (missing or unreadable files, audio device opened
      or refused, projects opened and saved, failed measurements, stream disconnections) and the
      error messages of Qt and FFmpeg
- [x] **Detailed log** option in the settings, off by default: every button press and every
      start and stop of a sound, to reproduce a problem that happened during a show
- [x] In the About window: **Open the log folder** and **Copy the diagnostic information**
      to paste into a bug report
- [x] Nothing personal in the log (the home folder is replaced by `~`) and nothing is ever
      sent automatically: the user chooses to share it
- [x] A "Reporting a problem" section in the troubleshooting chapter of the manual

---

## 1.5 — More effects

More ways to shape the sound of each button, for radio and theatre. All effects are per
button and use the existing effects chain and effects dialog.

- [x] **Effect presets:** one click for "telephone", "behind a door", "megaphone",
      "cathedral", "small room"; built from the equalizer and reverb that already exist,
      then adjustable
- [x] **High-pass and low-pass filters** with an adjustable frequency (muffled sound from
      the next room, telephone or walkie-talkie voice)
- [x] **Echo / delay:** time, repeats and mix
- [x] **Compressor / limiter** to even out the level of spoken jingles and ambiences
- [x] **Random variation:** a slightly different pitch or volume at each play, for
      repeated sounds such as footsteps, applause or doors
- [x] **Reverse playback**
- [x] **Distortion / bit crusher** (old radio, damaged speaker, robot voice)
- [x] **Mono and stereo width**, to check a mix on a mono system
- [x] **Seamless loop:** crossfade between the end and the start of a looped sound

---

## 1.6 — Cue list

Run a show from a numbered list that follows the script, with one **GO** button.
This is how theatre sound is usually operated.

- [x] **Cue list** per project: numbered cues ("Q12 — the postman enters") with a
      note for the operator and the page or line of the script
- [x] A cue is a button, a group (1.4) or a list of actions (play, stop, fade,
      set volume)
- [x] Large **GO** button and key (Space by default); shows the current cue and the
      next one
- [x] **Auto-follow:** a cue can start by itself when the previous one ends, or after
      a delay
- [x] Move the cursor back or forward without playing; jump to a cue for rehearsals
- [x] **Fade all:** bring everything down over a chosen time, for a blackout or an
      interval
- [x] Print or export the cue list (PDF) for the stage manager
- [x] **Spreadsheet:** import and export the cue list as CSV
- [x] **Undo GO:** take back a GO fired by mistake
- [x] MIDI and remote control of GO, back and fade all

---

## 1.7 — Features: only what you need

Radio studios and theatres use different parts of the program. A radio host has no
use for the cue list, a stage manager none for the time announcement. Each person
should see only the features they work with.

- [x] **Features** tab in the settings: one switch per part (cue list, linked
      sounds, stream, time announce, hot jingles, volume and effects, MIDI); a hidden
      part disappears from the window and nothing is lost, the data stays in the file
- [x] A first-start question: show everything, or choose the features
- [x] A hidden part also disables its keyboard shortcuts and MIDI actions, so that
      a key never fires something that cannot be seen
- [x] A hidden part that still holds data (cues, groups, hot jingles) says so in the
      window
- [x] The settings window is split into tabs (Features, Audio, Cue list, Display, Jingle
      buttons), and the options of a hidden part are greyed out
- [x] A livelier **display**: seven-segment countdown and clock, progress bar, elapsed and
      total time, number of sounds on air, the cue GO would start next, and animated
      spectrum bars
- [ ] Ready-made profiles (radio, theatre…), once people who work in them have said what
      they hide; for now everyone ticks what they use

---

## 1.8 — Show safety

Nothing should go wrong during a performance.

- [x] **Show mode:** locks every editing action (assign, delete, move, paste,
      settings); only playing remains possible; unlocked by a long press or a code
- [x] **Autosave** after every change, with history: undo / redo
- [x] **Crash recovery:** reopen the project as it was, with a report of what
      happened
- [x] **Pre-show check:** one button checks that every sound of the project exists
      and decodes, and that the audio outputs respond
- [x] **Audio device reconnection:** if a USB sound card disappears and comes back,
      playback resumes on it without restarting the program
- [x] **Preloading:** load a whole project into memory (a show typically uses a few
      dozen sounds) so that no disk access happens while playing
- [x] Clear warning when a sound cannot play, without stopping the others
- [x] **Settings in a dedicated folder:** keep the program's settings in a folder of
      your choice, for example on a USB stick, shared by the Windows portable version
      and the Linux AppImage

---

## 1.9 — Listening and outputs

- [x] **Pre-listen** on headphones through a second output, without sending anything
      to the house
- [x] **Multiple outputs:** send each button, group or cue to chosen outputs or
      channels (front of house, monitors, a backstage speaker for a "real" phone
      ring)
- [x] Level meter per output
- [x] Volume and limiter per output
- [x] If a sound card disappears, its sounds go to the main output or to a backup card
- [x] **Play / pause the computer's player:** a button that does what the media key of a
      keyboard does, to pause and resume the music of another program

---

## 1.10 — Advanced cue list

- [x] **Loop points** inside a sound, with a number of repeats
- [x] **Devamp:** at GO, the current loop finishes, then the sound carries on
- [x] **Markers** in a sound that fire a cue
- [x] **Rehearsal resume:** start again from any cue, with the ambiences that should be
      running at that moment
- [x] **Full-screen cue view:** the cue line and the notes in large type
- [x] **Playlist** on a button, with a crossfade between the sounds
- [x] **Random draw** between several sounds on a button

---

## 1.11 — A new interface

The windows are rewritten with a more modern toolkit (Qt Quick), with a new look. The part
of the program that plays the sounds does not change, and projects open as they are. This
version adds no other feature: everything that 1.10 does must first work in the new
interface.

- [ ] **Studio view:** the grid of buttons, the palettes as tabs and the cue list beside
      them. The program opens on this view
- [ ] **Show view (F11, optional):** the cue list in large type, with a very large GO
      button, the sounds on air and the notes, to be read from a distance in the dark
- [ ] **Buttons in relief**, which sink while they play, each with its small vertical
      volume slider and its padlock
- [ ] The green seven-segment display, the spectrum bars and the level meter are kept
- [ ] Every window in the new look: waveform, effects, cues, projects, outputs, settings
- [ ] **Ready for touch screens:** larger targets, and every menu can be reached without a
      right click
- [ ] Keyboard shortcuts, MIDI, languages, light and dark themes and show mode are kept
- [ ] A beta version, offered next to the current interface before replacing it

---

## 1.12 — Android

The program itself on a tablet, then on a phone: the sounds are played by the device, with
no computer.

- [ ] **Tablet:** the same interface, adapted to fingers
- [ ] **Phone:** a simpler layout, with fewer buttons on the screen
- [ ] Open on the tablet a show prepared on the computer, with all its sounds
- [ ] Sounds keep playing with the screen off or with another application in front
- [ ] Start latency measured on several devices, with the loudspeaker, headphones and a
      USB sound card
- [ ] Several outputs and pre-listening, where the device allows it

---

## 1.13 — Control, controllers and sharing

The program sends commands to lighting and video software, and answers to more controllers.

- [ ] **Send OSC and MIDI messages** from a button or a cue
- [ ] **Ready-made templates** for QLC+ (lighting) and OBS (video)
- [ ] **Stream Deck**, first through Bitfocus Companion
- [ ] **OSC** control, for lighting desks and show controllers
- [ ] **Keyboard shortcut per button**
- [ ] USB foot pedal support (as a keyboard or MIDI device)
- [ ] Optional MIDI feedback to light the pads of a controller

### Sharing

A show prepared once, then carried to every computer of the team. Sounds are always played
from a local copy.

- [ ] **Update from a shared folder:** bring a local copy of a project and its sounds up to
      date from a folder synchronised by another program (Google Drive, Dropbox, Nextcloud)
      or from a USB stick
- [ ] **WebDAV:** the same from a WebDAV server (Nextcloud, many network drives)
- [ ] **Import a project from a web address**, to hand out a ready-made show

---

## 1.14 — Remote control and actors

Sounds can be triggered away from the computer: by the operator from the wings,
or by an actor on stage (a phone ring, a doorbell, a gunshot that must match the
gesture exactly).

### Operator remote

- [ ] **Web remote:** a page served on the local network to run GO, the buttons and
      fade all from a phone or tablet in the wings

### Actor triggers

- [ ] **Actor page:** a phone web page with one to four very large buttons, each
      linked to a chosen sound, group or cue; usable without looking at the screen,
      with a vibration when the sound starts
- [ ] **Wireless remotes:** Bluetooth presentation clickers and camera shutter
      remotes send key presses; any key they send can be linked to a sound
      (see the keyboard shortcuts in 1.13), so a remote hidden in a pocket or a prop
      becomes a trigger
- [ ] **DIY buttons:** a simple HTTP or OSC message (for example from an ESP32 Wi-Fi
      button built into a prop) can trigger a sound
- [ ] **Safety for actor triggers:**
  - each trigger only reaches the sounds it is linked to, never the rest of the show
  - the operator **arms** each trigger for the scene where it is needed and sees
    when it fires; a disarmed trigger does nothing
  - protection against double presses (configurable dead time)
  - triggers keep working in show mode, which only locks editing
  - access to the web pages is protected by a code shown on the operator's screen

---

## 1.15 — Sound library and radio

Find a sound quickly, and more automation on air.

- [ ] **Sound library:** browse the folders of sound effects and ambiences, with
      tags, favourites and instant search; drag a sound onto a button; preview on
      the pre-listen output
- [ ] **Search sounds on Freesound** and put them on a button, keeping the name of the
      author and the licence
- [ ] **Credits sheet:** the author and the licence of every sound of a show, ready to
      export
- [ ] **Schedule:** start any button at chosen times and days
- [ ] **Segue point** in a sound: the next one starts a little before the end
- [ ] **Broadcast log**, ready to export

---

## 1.16 — Simple pictures and video

One screen for the audience, without complex effects.

- [ ] Show a picture, a video or a text full screen on a second screen
- [ ] Fade in, fade out and fade to black
- [ ] Start from a button or a cue, with the sound sent to the chosen output
- [ ] A black screen at rest, so that the audience never sees the desktop

---

## Throughout: performance and stability

These items are worked on alongside the versions above.

- [ ] Real-time priority for the audio thread where the system allows it
- [x] Log of events and audio dropouts, easy to attach to a bug report
- [ ] Automated tests extended to the new features; tests run on Linux and Windows
      for every change
- [ ] Measure and reduce start latency and memory use with large palettes
- [ ] Packages: AUR, Flathub (a Windows installer and a Flatpak file are already published
      with each release)
- [ ] macOS: test on real Macs and leave the beta, Intel build, signing by Apple
      (the Apple silicon disk image is already built for each version, in beta)
- [ ] A demonstration project with free sounds

---

## Ideas for later

Not scheduled yet; feedback welcome.

- Timecode (LTC / MIDI timecode) to follow a video or a light show
- Several operators on one show (shared project over the network)
- Recording of the program output
- **Animated pan and pitch over time** (a passing car, an aeroplane, the Doppler effect). It
  needs an editor for curves over time, which does not exist yet
- **Movable side panel**: a dock that can also sit at the top or at the bottom of the window
  (with a wide, low layout of its tabs) or float as a window of its own, for example on a
  second screen. It would need a way to find it again and put it back, and the position
  would be remembered between runs
- Live microphone inputs, and recording into a button
- Effect plugins (LV2, VST3, CLAP)
- Surround sound (5.1, 7.1)
- Text to speech, for provisional announcements
- A second computer kept in step, ready to take over
- Direct control of lights (Art-Net, DMX)
- Several screens, video mapping, NDI
- Show stopwatch, and a picture attached to a cue
- Comparing two versions of a project
- Quiz mode with buzzers
