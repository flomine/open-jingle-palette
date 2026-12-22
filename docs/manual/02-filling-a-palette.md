# 2. Filling a palette

English | [Français](02-filling-a-palette.fr.md) | [Español](02-filling-a-palette.es.md) | [Português (Brasil)](02-filling-a-palette.pt.md) · [Contents](README.md) · Previous: [Getting started](01-getting-started.md) · Next: [Playing](03-playing.md)

## Assign sounds

There are three ways to put a sound on a button:

- **Drag and drop** one or more audio files from your file manager onto a button.
  Several files fill the following free buttons, in order.
- **Assign mode**: click **Assign** (key **A**). All buttons get a purple outline;
  click one and choose its file.

  ![Assign mode](images/en/assign-mode.png)

- **Button menu**: right-click a button, then **Assign a file…**.

Almost any audio format works: MP3, WAV, FLAC, OGG, Opus, M4A/AAC, WMA, AIFF, MP2…
A button that is playing cannot be changed: stop it first.

## The button menu

Right-click a button (or press the **Menu** key when it has the focus) to open its menu:

![The menu of a button](images/en/button-menu.png)

- **Play** / **Stop** and **Pause** / **Resume**
- **Assign a file…**
- **Label…**: text shown on the button instead of the file name
- **Colour**: ten preset colours, **Other…** for any colour, or **No colour**
- **Volume and effects…** and **Start position…** (see [chapter 4](04-adjusting-a-sound.md))
- **Loop** and **Play mode** (see [chapter 4](04-adjusting-a-sound.md))
- **Play after the time signal** (see [chapter 6](06-time-announce-and-streams.md))
- **Clear**: empties the button
- **Copy**, **Paste** and **Paste settings only** (see below)
- **Row** and **Column**: insert or delete a row or column (see [chapter 5](05-palettes-and-hot-jingles.md))
- At the bottom, in grey: the full path of the file

## Copy and paste

**Copy** (**Ctrl+C** with the pointer over the button) memorises a button with all its
settings: sound, label, colour, volume, effects, start and end positions, loop and play
mode. **Paste** (**Ctrl+V**) puts it on another button, in the same palette, in another
palette or among the hot jingles. If the target already has a sound, the program asks
before replacing it.

**Paste settings only** (**Ctrl+Shift+V**) applies just the volume, the effects and the
colour to a button that already has a sound, which keeps its sound, label and play mode.
It is a quick way to give the same volume and effects to several buttons.

A button that is playing cannot be changed, so nothing is pasted onto it.

## Move and copy by dragging

A plain press plays the button at once, so to drag one, hold **Shift** (to move it) or
**Ctrl** (to copy it) while you press and drag, then drop it on another button, in the
palette or among the hot jingles.

- **Shift + drag** moves the button. If the target has a sound, the two buttons swap
  places, so nothing is lost.
- **Ctrl + drag** copies the button with all its settings. If the target has a sound,
  the program asks before replacing it.

A button that is playing cannot be moved or replaced.

## Labels and colours

By default a button shows the name of its file, with underscores replaced by spaces
(`Door_slam.wav` becomes *Door slam*). Use **Label…** to write something else, for
example a cue number or a shorter name. Leave it empty to come back to the file name.

Colours help to find a sound at a glance: for example one colour per kind of sound
(ambiences, effects, music) or per character. Text automatically turns dark on light
colours.

The font, the size of the labels and what is shown in the corners are chosen in the
settings (see [chapter 8](08-settings.md)).
