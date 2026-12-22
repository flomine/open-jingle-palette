# 9. Coming from Jingle Palette

English | [Français](09-coming-from-jingle-palette.fr.md) | [Español](09-coming-from-jingle-palette.es.md) | [Português (Brasil)](09-coming-from-jingle-palette.pt.md) · [Contents](README.md) · Previous: [Settings](08-settings.md) · Next: [Using it in the theatre](10-theatre.md)

Open Jingle Palette reads the palettes of Jingle Palette 4.x for Windows.

## Import your palettes

1. Copy the whole Jingle Palette folder, with its sounds, to the computer (it can stay
   where it is on Windows).
2. In the **Palettes** tab, click **Import…** and choose the `palette.ini` file of that
   folder.
3. All palettes are added after yours, with their buttons, volumes and loops. A message
   says how many were imported and how many sounds could not be found.

The paths are converted automatically:

- relative paths start from the folder of `palette.ini`;
- Windows paths that do not exist on this computer (another drive letter, another
  folder) are looked up next to `palette.ini`;
- on Linux, upper and lower case letters do not need to match.

Sounds still missing appear in red with *file not found*: reassign them with
**Assign** (see [chapter 2](02-filling-a-palette.md)).

## What changes

| Jingle Palette | Open Jingle Palette |
|----------------|---------------------|
| Volume from 0 to 100 | Volume in decibels (100 becomes 0 dB, 50 becomes −6 dB) |
| Save the palette | Not needed: every change is saved at once |
| Keys R, H, M, A, N, C, E, L, Esc | Same keys |
| One time announce file | Built-in pips or any sound, optional jingle, every hour |

And everything that is new: hot jingles, effects, play modes per button, colours and
labels, MIDI, auxiliary output, Linux… See the
[list of features](../FEATURES.md).
