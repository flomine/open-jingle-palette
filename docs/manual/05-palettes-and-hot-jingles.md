# 5. Palettes and hot jingles

English | [Français](05-palettes-and-hot-jingles.fr.md) | [Español](05-palettes-and-hot-jingles.es.md) | [Português (Brasil)](05-palettes-and-hot-jingles.pt.md) · [Contents](README.md) · Previous: [Adjusting a sound](04-adjusting-a-sound.md) · Next: [Time announce and streams](06-time-announce-and-streams.md)

## Palettes

A palette is a page of buttons, 5 rows of 6 by default. Use as many as you need: one per programme, per
show, per act or per scene.

![The Palettes tab](images/en/tab-palettes.png)

The **Palettes** tab of the side panel lists them:

- Click a name, or use **▲** / **▼** (keys **Page Up** / **Page Down**), to show a
  palette. Sounds that are playing keep playing when you change palette.
- **New** (key **E**) creates an empty palette.
- **Rename** (or double-click the name).
- **Duplicate** makes a copy, for example to prepare a variant of a show.
- **Normalise the palette** brings all its sounds to the same loudness (see *Adjusting a
  sound*).
- **Delete** asks for confirmation, and refuses while a sound of the palette is playing.

## Rows and columns

Each palette has from 1 to 12 rows and from 3 to 10 columns, for example 4 columns on a
small touch screen. The **Grid** box at the bottom of the **Palettes** tab shows the
size. **+ row** and **+ column** add one at the bottom or on the right; **− row** and
**− column** delete the last one.

To work in the middle of the palette, right-click a button and use its **Row** or
**Column** submenu: insert before or after it, or delete it. The following rows or
columns move with it, and the buttons keep their settings.

![The Row and Column submenus of a button](images/en/row-menu.png)

A row or column that holds sounds is never deleted with its sounds. The program names
the buttons in the way (for example "Row 4 holds 2 sounds (buttons 19, 22)") and offers
to move them to free buttons, the nearest ones after the row or column, before deleting
it. If there are not enough free buttons, nothing changes. The grid does not change while
a sound of the palette is playing.

Buttons are numbered row by row, so inserting or deleting a row or column changes the
number of the buttons that follow, which matters for MIDI bindings.

## Hot jingles

The row above the palette holds the **hot jingles** (H1, H2…). They stay on screen
whatever the palette shown: station ID, applause, a blackout sound, a music to cover a
technical problem…

They work like the other buttons: drag a file onto them, right-click for their menu.
The settings choose one row (6 buttons), two rows (12 buttons) or none
(see [chapter 8](08-settings.md)).

## Projects

To keep a whole show in one file and move it to another computer with its sounds, see
[chapter 12](12-projects.md).

## Backups and transfers

- **Export…** saves all palettes and hot jingles in one JSON file: a backup, or a way
  to move them to another computer.
- **Import…** adds the palettes of such a file to the current ones. It also reads the
  `palette.ini` files of Jingle Palette (see [chapter 9](09-coming-from-jingle-palette.md)).

The exported file contains the paths of the sounds, not the sounds themselves. On
another computer, keep the same folders, or reassign the buttons shown as
*file not found*.
