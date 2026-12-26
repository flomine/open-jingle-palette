# 12. Projects

English | [Français](12-projects.fr.md) | [Español](12-projects.es.md) | [Português (Brasil)](12-projects.pt.md) · [Contents](README.md) · Previous: [Troubleshooting](11-troubleshooting.md) · Next: [Linked sounds](13-linked-sounds.md)

A project keeps a whole show in one file: its palettes, its hot jingles, the folder of
its sounds and a few settings. You can have one project per programme, play or tour, and
move a project to another computer with its sounds.

## The Project tab

The **Project** tab of the side panel shows the project that is open and has the
commands:

- **New…** creates an empty project in a file you choose. The folder of that file
  becomes the sound folder of the project.
- **Open…** opens a project file (`.ojp`). The recent projects are listed below;
  double-click one to open it.
- **Save as…** keeps the palettes you see in a project file. This is how to turn your
  current palettes into a first project: nothing is lost, and the default palettes stay
  as they were.
- **Close** goes back to the default palettes, the ones you had before using projects.

The program opens the project that was open the last time it ran. Every change is saved
in the project file as you work, like it was for the default palettes. A project cannot
be opened, created or closed while a sound is playing.

## The sound folder

The **Sound folder** of a project is the folder its sounds live in. Sounds inside it are
saved with a path relative to it, and the folder itself is saved relative to the project
file. So if you copy the whole folder (project file and sounds) to a USB stick, to
another computer, even under another operating system, the project finds its sounds
again.

Sounds outside the sound folder keep their full path, and so do web streams. Choose
another folder with **Choose…**, or **None** to save every path in full.

## Missing sounds

When a sound file has been moved, renamed or deleted, its button shows an error. The
**Missing sounds…** button of the Project tab lists every sound that cannot be found,
once, with the buttons that use it. The program also tells you when you open a project
with missing sounds.

- **Search a folder…** looks for the sounds in a folder and its subfolders. It matches
  the file name first (the case does not matter, so it also works when a project comes
  from Windows). If several files have the same name, it keeps the one with the same size
  and content as the original, using the fingerprint saved with the project. If a file
  has been renamed, it finds it by its size and content.
- **Locate…** (or a double-click on a line) lets you choose the file of one sound. If the
  file has the same name, the program takes it that the whole folder moved and relinks the
  other sounds that were in that folder, as long as they are there.

If several files have the same name and nothing tells them apart, the program does not
guess: use **Locate…**. Nothing changes until you click **Relink**.

## Collecting the sounds

To carry a complete show in one folder, use **Collect sounds…** in the Project tab. The
project must have been saved first. The program copies every sound file the project
uses into a **Sounds** folder next to the project file, then makes that folder the sound
folder of the project. After that, the project folder alone (the `.ojp` file and
`Sounds`) is the whole show: copy it to a USB stick or another computer and open it.

- Each file is copied once, even if several buttons use it. Two different files with the
  same name get "(2)", "(3)"… in the copy.
- A sound that is already in the **Sounds** folder, or that has an identical copy there, is
  not copied again.
- The original files are not touched, and nothing is overwritten.
- The program shows the size to copy before it starts, checks the free space, and can be
  cancelled; in that case, or if a file cannot be copied, the project is left unchanged.
- Sounds that cannot be found stay as they are (see *Missing sounds* above); web streams
  are not copied.

The time announce sounds (the time signal and the jingle played after it) are program
settings, not part of the project, so they are not collected.

## Everything on a USB stick

From version 1.8, the program can keep its settings on a stick instead of on the computer,
and the Windows portable version and the Linux AppImage then share them. Create an empty
folder named **`openjp-data`** next to the programs:

```
USB stick
├── openjp-data/            the settings, shared by both
├── Windows/
│   └── OpenJinglePalette/  the unzipped portable version (openjp.exe)
├── Linux/
│   └── OpenJinglePalette-….AppImage
└── MyShow/
    ├── MyShow.ojp
    └── Sounds/
```

The program looks for this folder next to itself and up to two folders above. When it finds
it, the settings, the default palettes, the automatic backups and the logs are written
there. Without it, everything stays on the computer, as before. To check that the folder is
taken into account, open **Settings**, **Display** tab: it shows **Settings kept in:** and
the folder.

- The first time, the folder receives the settings and the default palettes of the
  computer you are on, which are left as they are.
- Files on the stick are remembered relative to it, so the drive letter does not matter.
- The audio outputs and the MIDI device are remembered for each system, because their
  names differ: choose them once under Windows and once under Linux.
- Sounds that are only on a computer do not travel: use a project and **Collect sounds…**.
- Use a stick formatted in exFAT, and eject it properly. If Linux refuses to start the
  AppImage from the stick, copy it to the computer together with `openjp-data`, and copy that folder back to the stick
  when you have finished.

## What a project holds

- all the palettes, with the size of their grid, and the hot jingles;
- the button settings: sound, label, colour, volume, effects, positions, play mode;
- the palette that was shown, **Auto mix**, **Auto repeat**, **Touch play** and the
  number of rows of hot jingles.

The program also records the size and a fingerprint of each sound file when it saves
the project. The fingerprint does not change if the file is copied or renamed; it is used
to find a sound again when it has moved.
