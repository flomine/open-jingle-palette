# 5. Palettes and hot jingles

English | [Français](05-palettes-and-hot-jingles.fr.md) · [Contents](README.md) · Previous: [Adjusting a sound](04-adjusting-a-sound.md) · Next: [Time announce and streams](06-time-announce-and-streams.md)

## Palettes

A palette is a page of 30 buttons. Use as many as you need: one per programme, per
show, per act or per scene.

![The Palettes tab](images/en/tab-palettes.png)

The **Palettes** tab of the side panel lists them:

- Click a name, or use **▲** / **▼** (keys **Page Up** / **Page Down**), to show a
  palette. Sounds that are playing keep playing when you change palette.
- **New** (key **E**) creates an empty palette.
- **Rename** (or double-click the name).
- **Duplicate** makes a copy, for example to prepare a variant of a show.
- **Delete** asks for confirmation, and refuses while a sound of the palette is playing.

## Hot jingles

The row above the palette holds the **hot jingles** (H1, H2…). They stay on screen
whatever the palette shown: station ID, applause, a blackout sound, a music to cover a
technical problem…

They work like the other buttons: drag a file onto them, right-click for their menu.
The settings choose one row (6 buttons), two rows (12 buttons) or none
(see [chapter 8](08-settings.md)).

## Backups and transfers

- **Export…** saves all palettes and hot jingles in one JSON file: a backup, or a way
  to move them to another computer.
- **Import…** adds the palettes of such a file to the current ones. It also reads the
  `palette.ini` files of Jingle Palette (see [chapter 9](09-coming-from-jingle-palette.md)).

The exported file contains the paths of the sounds, not the sounds themselves. On
another computer, keep the same folders, or reassign the buttons shown as
*file not found*.
