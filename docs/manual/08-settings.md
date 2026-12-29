# 8. Settings

English | [Français](08-settings.fr.md) | [Español](08-settings.es.md) | [Português (Brasil)](08-settings.pt.md) · [Contents](README.md) · Previous: [MIDI control](07-midi.md) · Next: [Coming from Jingle Palette](09-coming-from-jingle-palette.md)

Click **Settings** at the bottom right. The window has seven tabs: **Features**, **Audio**, **Outputs**,
**Cue list**, **Show mode**, **Display** and **Jingle buttons**.

![The settings window](images/en/settings.png)

## Features

The first tab of the settings window, **Features**, lists the parts of the program
that can be hidden: the cue list, linked sounds, the stream, the time announce, the hot
jingles, the outputs and pre-listening, the volume and effects window of a button, MIDI, and show mode. Untick what you do not use.

- A hidden part disappears from the window, and its keys and MIDI actions stop working, so
  that a key never starts something you cannot see.
- Nothing is deleted. A project that holds cues, groups or hot jingles keeps them, and the
  window says so under the unticked part. Tick it again and everything is back.
- **Show everything** ticks all the boxes.
- The options of a part that is switched off (the cue list keys, the hot jingle rows) are
  greyed out in their tabs.

On the very first start, the program asks whether to show everything or to let you choose.

## Audio

- **Output device**: the sound card or output used. *System default* follows the system
  settings. If the chosen device is missing, the program uses the default one and says
  so; without any device, it keeps working silently.
- **Auxiliary output**: a second device that receives a copy of the sounds, for example
  a virtual audio cable feeding a streaming encoder, or a recorder. The main **Volume**
  slider does not affect it, so turning down the studio speakers never changes what is
  sent. **Auxiliary level** sets its own level.
- **Auto mix fade**: how long auto mix takes to fade out the other sounds.
- **Normalisation target**: the loudness, in LUFS, that normalised buttons are brought to
  (−23 by default).

## Outputs

![The Outputs tab](images/en/settings-outputs.png)

An output is a pair of channels of a sound card. Besides the main output, chosen in the
*Audio* tab, up to seven more can be set up: a loudspeaker backstage for a telephone that
rings on stage, the monitors, the foyer… The last line is for the **headphones** used to
[pre-listen](03-playing.md#the-modes).

- **Name**: the name shown in the menus. It is free: *Backstage*, *Foyer*.
- **Sound card** and **Channels**: where the output is plugged. A card with four or eight
  outputs can serve several lines, each on its own pair of channels.
- **Limiter**: no sound leaves the output above this level. It is set to −0.1 dB, just
  enough to avoid the harsh distortion of several loud sounds played together. 0 dB turns
  it off.
- **Delay**: holds the output back by up to 500 ms, so that two outputs are heard together. An output on a second sound card is about 0.05 to 0.1 s late: give the main output a delay, and raise it until the echo is gone. Leave 0 when the outputs are not heard together.
- **Main if missing**: when the sound card of this output is not connected, its sounds go to
  the main output instead of being lost.
- **Backup of the main output**: the sound card that takes over if that of the main output
  is unplugged during a show, until it is back.

These settings belong to the computer, not to the project. A project remembers only the
numbers of the outputs its buttons use: on another computer, set up the same numbers with
the sound cards found there.

## Cue list

- **GO key**: the key that fires the next cue (Space by default).
- **Undo GO key**: the key that takes back the last GO (Backspace by default).
- **Fade all duration**: how long **Fade all** takes to bring everything down.

These options are greyed out when the cue list is switched off in **Features**.

## Display

- **End warning**: how many seconds before the end the display and the button turn red;
  0 turns the warning off. **Warning colour** chooses its colour.
- **Time format** and **Date format**: for example `HH:mm:ss` and `dddd d MMMM yyyy`; the
  **Preview** shows the result.
- **Show the sound spectrum in the display**: the bars between the text and the countdown
  (on by default). They are left out when the window is too narrow.
- **Keep the window above the others**: useful when another program runs on the same
  screen.
- **Language**: English, French, Italian, Spanish, German, Greek, Hungarian, Brazilian Portuguese or the language of the system. It changes at the next
  start.
- **Colour scheme**: dark (the default, easy on the eyes in a dimmed studio) or light
  (for a bright room). It changes at once, with no restart. The clock and the level
  meter stay on a dark screen in both.
- **Detailed log (every press of a button)**: the log file always records problems and
  useful events; this also writes every button pressed, to find a problem that happened
  during a show (see [Troubleshooting](11-troubleshooting.md)).
- **Side panel**: right (the default) or left. The panel of tabs (palettes, time, stream,
  project, groups) changes side at once, for example to suit a left-handed operator or
  the layout of the desk.
![Settings, light scheme](images/en/settings-light.png)
- **Check for a new version at startup**: asks GitHub for the latest release and shows a
  link when there is a newer one. Nothing else is sent. The same check is available at
  any time in **About**.
- **Settings kept in**: only shown when the program uses an `openjp-data` folder, for
  example on a USB stick; it says which one (see [Everything on a USB
  stick](12-projects.md#everything-on-a-usb-stick)).

## Jingle buttons

- **Label font**, **Bold** and **Largest label size**: labels shrink to fit small
  buttons but never grow beyond this size.
- **Show button numbers** and **Show the length of idle jingles**: the small texts in the
  corners.
- **Show the volume of each button in % instead of dB**: the volume slider and the badge
  use percent of the original level (100 % is 0 dB). Files are not affected.
- **Show a volume slider on each button**: the lockable slider along the right edge.
- **Show the indicators of the buttons as icons**: loop, play mode, start position,
  volume, normalisation, effects and keep-playing appear as small icons on dark discs
  instead of letters (see [Getting started](01-getting-started.md)).
- **Raised buttons (3D look)**: a gradient, a light edge and a shadow give the buttons some
  relief; a button that is pressed or playing sinks. Untick it for flat buttons.
- **Hot jingles**: none, one row (6 buttons) or two rows (12 buttons).
