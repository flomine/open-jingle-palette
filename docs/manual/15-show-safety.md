# 15. Show safety

English | [Français](15-show-safety.fr.md) | [Español](15-show-safety.es.md) | [Português (Brasil)](15-show-safety.pt.md) · [Contents](README.md) · Previous: [The cue list](14-cue-list.md)

Nothing should go wrong during a performance. This chapter gathers what the program does
to protect a show.

## Autosave, undo and backups

Every change is saved at once (in the project file if a project is open). On top of that:

- **Undo** and **Redo** (buttons of the *Palettes* tab, **Ctrl+Z** and **Ctrl+Shift+Z**) go
  back and forward through the changes of the session: assignments, moves, volumes, groups,
  cues… Changes that follow each other quickly, like dragging a slider, make one step.
  Opening or closing a project starts a new history. Undo is locked in show mode.
- **Backups**: about every five minutes, while you work, a dated copy of the palettes is
  kept (the last 40). **Backups…** opens their folder; to bring one back, use **Import…**
  in the *Palettes* tab and choose the file.

## Sounds in memory

With **Load the sounds of the project into memory** (settings, on by default), the program
decodes every sound of the project in the background as soon as it is opened, starting
with the palette that is shown; the status bar shows the progress. Played from memory,
a sound touches neither the disk nor the decoder, so a slow or sleeping disk, a network
folder or a busy computer cannot make a jingle late. It uses about 23 MB per minute of
sound; the **memory limit** (1 GB by default) stops it there, and the sounds that do not
fit are simply played from the disk as before. Streams cannot be loaded. A sound that is
changed on the disk is read again.

## Pre-show check

In the *Project* tab, **Pre-show check…** opens every sound of the project, reads the
beginning of it, and reports what is wrong: a file that is missing or damaged, a start
position beyond the end of the sound, a group or a cue that points to a button that no
longer exists, and an audio output that does not answer. It also names the outputs used by the
project that are not set up on this computer or whose sound card is not connected. Streams cannot be checked in
advance. Run it before going on air.

If a sound still cannot play during the show (a group or a cue starts it), a message in
the status bar says which one, it is written in the log, and the other sounds carry on.

## If the sound card disappears

If a USB sound card is unplugged (or its cable is shaken loose) during a show, the status
bar says so and the program tries every few seconds to open the output again. As soon as the
card is back, playback resumes on it **without restarting the program**; the sounds that
were playing are kept. The same happens when the card you chose is plugged in after the
program started on another one. Each event is written in the log.

In the meantime, the sounds need not stop: choose a **Backup of the main output** in the
*Outputs* tab of the [settings](08-settings.md#outputs) and it takes over, and leave **Main if
missing** ticked so that the sounds of another output go to the main one while its card is away.

## After a crash

While the program runs it keeps a marker file. If the program is killed, the computer
loses power or it crashes, the marker is still there at the next start, and the program:

- reopens the project that was open, on the palette that was shown, with the cue list
  cursor where it was and show mode still on if it was;
- keeps a copy of your files as the crash left them (**Backups…** folder, files named
  *after-crash-…*);
- tells you what happened, with the last events of the **log**. The log is the text file
  `openjp.log` in the program's data folder; attach it to a bug report.

## Show mode

**Show mode** (button in the bottom bar) locks every editing action: assigning sounds,
clearing, moving and pasting buttons, editing the palettes, the groups and the cues, the
settings and the project commands. Only playing remains possible: the buttons, the
palettes, GO, *Fade all*, *Stop all*, MIDI. The volume sliders on the buttons stay locked.

- Click the button to enter show mode. It turns red.
- To leave it, **hold the button for two seconds**, or, if you set an **unlock code** in
  the settings, click it and type the code.
- Show mode is remembered: if the program is restarted in the middle of a show, it comes
  back locked.
