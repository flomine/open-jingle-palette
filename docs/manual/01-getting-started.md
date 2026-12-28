# 1. Getting started

English | [Français](01-getting-started.fr.md) | [Español](01-getting-started.es.md) | [Português (Brasil)](01-getting-started.pt.md) · [Contents](README.md) · Next: [Filling a palette](02-filling-a-palette.md)

## Install and start

Download the latest version from the
[releases page](https://github.com/flomine/open-jingle-palette/releases):

- **Windows**: run the installer (`…-setup.exe`), then start *Open Jingle Palette* from
  the Start menu. The portable zip works too: unzip it and run `openjp.exe`.
- **macOS** (beta): open the `.dmg` and drag the app to *Applications*; the first time,
  right-click it and choose *Open* (see the [download page](../DOWNLOAD.md)). Testers are wanted.
- **Linux**: make the AppImage executable (`chmod +x OpenJinglePalette-*.AppImage`) and
  run it.

On first start, the program asks whether to show everything or let you choose the parts you
work with (see **Features** in [chapter 8](08-settings.md)), then the window shows an empty
palette called *My palette*.

## The window

![The main window](images/en/overview.png)

1. **Display**: the countdown of the sound on air in large seven-segment digits, its name
   and the palette, a progress bar, the spectrum bars, the time, the date and the week number
   (see [chapter 3](03-playing.md)). The countdown turns red a few seconds before the end.
2. **Peak meter**: the level of the left and right channels.
3. **Hot jingles**: buttons that stay on screen whatever the palette
   (see [chapter 5](05-palettes-and-hot-jingles.md)).
4. **Palette buttons**: one sound each, 5 rows of 6 by default (the grid can be changed, see
   [chapter 5](05-palettes-and-hot-jingles.md)). The number is in the top-left
   corner, the length or the time left in the bottom-right corner.
5. **Side panel**: the list of palettes, the time announce and the network stream.
6. **Modes**: *Auto mix*, *Auto repeat*, *Touch play*, *Assign* and *Pre-listen*
   (see [chapter 3](03-playing.md)).
7. **Volume**: the master volume of the main output.
8. **Stop all**: stops every sound at once (key **Esc**). Next to it: *MIDI*,
   *Settings* and *About*.

## Reading a button

![Buttons in different states](images/en/buttons.png)

- **Grey**: a sound is assigned and ready.
- **Green**: playing. The part already played is darker, and the time left is shown
  in the corner. A light green button is fading out.
- **Coloured**: a colour chosen for the button. While it plays, a stripe of its colour
  stays visible on the left.
- **Red with "file not found"**: the sound file has moved or been deleted.
- **Dark**: empty button, a little darker than the others.
- **Red outline**: the sound ends in a few seconds.

These descriptions use the dark colour scheme. In the light scheme the greys become
light and the empty buttons are the palest ones (see [Settings](08-settings.md)).

Small badges in the top-right corner show the settings of the button:

| Badge | Meaning |
|-------|---------|
| ⟳ | Loop |
| dB | Individual volume |
| FX | Effects (equalizer, reverb, speed) |
| CUE | Start position |
| STOP / REP / HOLD | Own play mode: press again to stop, to restart, or play while held down |
| KEEP | Protected: not stopped by a second press nor by auto mix |
| DUCK | Ducking: lowers the other sounds while it plays (see [chapter 13](13-linked-sounds.md)) |
| LU | Loudness normalised (see [chapter 4](04-adjusting-a-sound.md)) |

If you prefer pictures to letters, tick **Show the indicators of the buttons as icons** in
the [settings](08-settings.md). Each badge then becomes a small icon on a dark disc, which
stays readable on any button colour: a circular arrow (loop), a speaker (individual
volume), a sparkle (effects), a flag (start position), a square (STOP), a bar with an arrow
pointing back to it (REP), an arrow onto a bar (HOLD), a padlock (KEEP) and three equal
bars (normalised) and an arrow pointing down onto a line (DUCK).

## Saving

There is nothing to save: every change is written to disk immediately. To keep a copy
of all your palettes, use **Export…** in the *Palettes* tab
(see [chapter 5](05-palettes-and-hot-jingles.md)).

When you close the window while a sound is playing, the program asks for confirmation.
