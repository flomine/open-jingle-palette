# 15. Show safety

English | [Français](15-show-safety.fr.md) · [Contents](README.md) · Previous: [The cue list](14-cue-list.md)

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
