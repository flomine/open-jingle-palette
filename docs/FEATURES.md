# Features

English | [Français](FEATURES.fr.md) | [Español](FEATURES.es.md) | [Português (Brasil)](FEATURES.pt.md)

A complete list of what Open Jingle Palette can do. For what is planned, see the
[roadmap](ROADMAP.md).

## Palettes and buttons

- Palettes of 1 to 12 rows of buttons (5 rows of 6 by default), as many palettes as you
  like, switched with one click or with Page Up / Page Down; add, insert and delete rows and
  columns (3 to 10 columns); a row or column
  with sounds is only deleted after moving them to free buttons
- **Hot jingles**: one or two rows of buttons that stay available whatever the palette
- Custom label and colour for each button; choice of the label font and size, of the
  button numbers and of the jingle lengths shown on the buttons
- Per-button volume shown in dB or in % (global setting)
- Drag and drop audio files onto the buttons (several files fill the next free buttons)
- Copy and paste of a button with all its settings (Ctrl+C / Ctrl+V), also between palettes
  and to the hot jingles; **paste settings only** (Ctrl+Shift+V) applies volume, effects and
  colour without changing the sound
- Move a button by dragging it with Shift held (swaps with the target), copy it with
  Ctrl held
- Right-click menu on every button (or the Menu key): play, pause, assign a file,
  label, colour, volume and effects, start position, loop, play mode, use after the
  time signal, clear

## Playback

- Instant start: the beginning of every button is kept ready in memory, so the sound
  starts the moment the button is pressed
- Plays almost any audio format through FFmpeg: MP3, MP2, MP1, OGG/Vorbis, Opus,
  FLAC, WAV, AIFF, M4A/AAC, WMA, tracker modules and more
- **Auto mix**: starting a jingle fades out the ones already playing
- **Auto repeat**: pressing a playing button restarts it instead of stopping it
- **Touch play**: the jingle plays only while the button is held down
- **Play mode for each button**: follow the main buttons, press again to stop, press
  again to restart, or play while held down
- **No-stop protection**: a protected button keeps playing when pressed again or when
  auto mix starts another jingle
- Loop, start position (cue point), end position and offset for each button; pause and resume
- Pre-show check: one button verifies that every sound exists and decodes, and reports what is wrong
- A sound that cannot play is reported in the status bar and the log; the others keep playing
- Preloading: the sounds of the project are decoded into memory, so nothing is read from the disk while playing
- Audio device reconnection: playback resumes when a USB sound card comes back
- Crash recovery: the show reopens as it was, with a report and a log of events
- Undo / redo, and dated automatic backups of the palettes
- Show mode: locks every editing action during a performance; unlocked by a long press or a code
- Cue list: numbered cues with notes and script references, run with a large GO button (Space),
  auto-follow, undo GO, back / skip / jump for rehearsals, fade all, PDF export, CSV import / export (spreadsheet), MIDI control
- Linked sounds: groups of buttons (also from other palettes and the hot jingles) started by one
  press, each with its own delay, volume and action (stop, fade to a level, fade out, restart)
- Ducking: a voice lowers the other sounds (all, those of its palette, or the members of a group) while it plays,
  with its own amount, going-down and coming-back times
- Full-screen cue view: the next cue with its line and the notes in large type (F11)
- Rehearsal resume: start again from any cue, with the ambiences that should be running
- Repeated part inside a sound, a set number of times or until a cue lets it finish (devamp)
- Markers in a sound that fire a cue
- Several sounds on a button: a playlist with an optional crossfade, or one drawn at random at
  each press
- Waveform editor: zoom, playback cursor, and draggable start, end, offset and fade markers
- Volume slider on each button, locked by default (right-click to unlock) so that it
  cannot be moved by accident
- Loudness normalisation (EBU R128) per button or for a whole palette, measured in the
  background
- Sounds keep playing when another palette is shown

## Effects

Set for each button and heard live while adjusting them:

- Volume
- 7-band graphic equalizer (63 Hz to 16 kHz, ±12 dB)
- Distortion and bit crusher (old radio, damaged speaker, robot voice)
- Compressor and limiter, to even out the level of a spoken jingle or an ambience
- High-pass and low-pass filters (24 dB per octave, adjustable frequency)
- Reverb (amount, room size, damping) and echo (amount, time, repeats)
- Effect presets: telephone, behind a door, megaphone, cathedral, small room
- Reverse playback (files up to 3 minutes)
- Seamless loop: the end of a looped sound is crossfaded into its start
- Random variation of pitch and volume at each play
- Pan (left / right) and stereo width, down to mono
- Fade in and fade out for each button (up to 30 s), with a linear, logarithmic or S-curve shape
- Tempo, pitch and rate changes; countdowns show the real remaining time

## Projects

- **Everything on a USB stick**: with an `openjp-data` folder next to the program, the
  settings, palettes and backups stay on the stick, shared by the Windows portable version
  and the Linux AppImage
- A **project file** (`.ojp`) keeps a whole show: palettes, hot jingles, play modes and
  the folder of its sounds
- The **sound folder** of a project makes the paths of its sounds relative, so the project
  can be moved to another computer or operating system together with its sounds
- Recent projects list; the last project opens again at start-up
- **Collect sounds**: copies every sound of the project into a `Sounds` folder next to the
  project file, to carry a complete show in one folder
- **Missing sounds** window: lists the sounds that cannot be found and relinks them by
  searching a folder (by name, then by size and content fingerprint) or by pointing to one
  file, which also relinks the other sounds of the same moved folder
- The current palettes can be saved as a first project at any time

## Features

- Every part of the program can be hidden in the Features tab of the settings (cue list, linked sounds, stream, time announce, hot jingles, outputs, volume and effects window, MIDI, show mode), with its keys and MIDI actions; nothing is deleted and what a hidden part holds is kept; the options of a hidden part are greyed out
- On the first start, a question: show everything, or choose the features

## Display

- Large seven-segment countdown of the jingle on air, with a configurable end-of-jingle warning, a progress bar, elapsed and total time, and the number of sounds on air
- The cue GO would start next, shown on the display
- Animated spectrum bars (24 bands, green to red, with falling peak marks), which can be switched off
- Time, date and week number, in configurable formats
- Stereo peak meter
- Dark theme designed for dimmed studios and stages, and a light theme for bright rooms
- Corner indicators of the buttons as letters or as icons, readable on any button colour
- Raised, 3D-looking buttons (gradient, light edge, shadow), switchable to flat
- A log file for bug reports (version, system, devices, problems), with an optional detailed mode and a button to copy the diagnostic information
- Side panel on the right or on the left of the window, as you prefer

## Time announce and streams

- **Time announce**: plays a time signal (six built-in pips or any sound) at a chosen
  minute and second, optionally followed by a jingle, once or every hour; can fade
  out the network stream first
- Playback of Internet radio and network streams (HTTP, HTTPS, Icecast, Shoutcast…)

## Audio outputs

- Choice of the audio output device; keeps running without a sound card
- **Auxiliary output**: a copy of the jingles on a second device, with its own level and
  unaffected by the main volume, for example to feed a streaming encoder through a
  virtual audio cable
- **Several outputs**: up to seven outputs besides the main one, each on a pair of channels of
  any sound card; a button, a group or a cue chooses the ones it plays on
- **Pre-listening** on headphones: a button, or the waveform and effects windows, heard without
  sending anything on air
- Level meter, volume, limiter and delay (to line the outputs up) for each output
- If a sound card disappears, its sounds go to the main output or to a backup card, and come
  back with it

## Control

- **Music ⏯**: pauses and resumes the music player of the computer (Linux and Windows)
- Keyboard shortcuts (below)
- **MIDI control**: play the buttons and hot jingles, stop all, change palette or toggle
  the modes from a MIDI keyboard, pad controller or mixing console, set up by learning;
  pads held down work with touch play, and program changes can select the palette

### Keyboard shortcuts

| Key                  | Action                                               |
|----------------------|------------------------------------------------------|
| Space / Enter        | Press the focused button (Tab moves between buttons) |
| Space (can be changed) | GO, when there is a cue list                     |
| Backspace (can be changed) | Take back the last GO                        |
| Esc                  | Stop all jingles                                     |
| M                    | Auto mix on/off                                      |
| R                    | Auto repeat on/off                                   |
| H                    | Touch play on/off                                    |
| A                    | Assign mode: click a button to choose its file       |
| P                    | Pre-listen on/off: the buttons play in the headphones |
| E                    | New palette                                          |
| N                    | Time announce on/off                                 |
| C                    | Pick the jingle played after the time signal         |
| L                    | Go to the stream address                             |
| Page Up / Page Down  | Previous / next palette                              |
| F11                  | Cue list in full screen on/off                       |

## Files and settings

- Import of `palette.ini` files from Jingle Palette, with automatic conversion of
  Windows paths and lookup of moved files
- Export and import of all palettes as a JSON backup
- Palettes saved automatically and atomically after every change
- Check for a new version from the About dialog, or at startup if enabled
- Interface in English, French, Italian, Spanish, German, Greek, Hungarian and Brazilian Portuguese
- Runs on Linux and Windows; a **beta** version for macOS (Apple silicon) is built too and
  testers are wanted
