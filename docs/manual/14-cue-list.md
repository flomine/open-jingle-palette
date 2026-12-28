# 14. The cue list

English | [Français](14-cue-list.fr.md) | [Español](14-cue-list.es.md) | [Português (Brasil)](14-cue-list.pt.md) · [Contents](README.md) · Previous: [Linked sounds](13-linked-sounds.md) · Next: [Show safety](15-show-safety.md)

> The **Cues** tab, the GO button and its keys can be hidden: if they are missing, tick *Cue list* again in **Settings → Features** (see [chapter 8](08-settings.md)). The cues stay in the project.

In the theatre, the sound follows the script. The **Cues** tab of the side panel holds the
**cue list** of the show: numbered lines such as *Q12 — the postman enters*, played one
after another with a single large **GO** button. The cue list is saved with the palettes,
and with the project when there is one.

![The Cues tab](images/en/tab-cues.png)

## Writing the list

**Add** creates a cue after the selected one, with the next number. For each cue:

- a **number** (free text: *12*, *Q12*, *3A*), a **title**, the **script** reference (page
  or line) and a **note** for the operator;
- its **cue line**: the words, or what happens on stage, that the cue waits for. It is shown in
  large type in the full-screen view;
- what it **starts**: either **a group** (see [Linked sounds](13-linked-sounds.md)) or
  **a list of actions on buttons**. An action is *Play*, *Stop*, *Fade to a level*,
  *Fade out and stop*, *Restart* or *Finish the repeated part*, with its own delay, volume or level and fade time. Any
  button can be used, in any palette or among the hot jingles; a cue keeps finding its
  button when the button is moved, but not when it is cleared or replaced by a copy.
  *Fade to a level* with a fade time of 0 simply sets the volume;
- the **outputs** its sounds go to, for this cue only; otherwise those of the group or of the
  buttons (see [Several outputs](03-playing.md#several-outputs));
- when it **starts**: *only when I press GO*, *after the previous cue starts* or *after
  the previous cue ends*, with a wait. A cue that follows is marked **↪** in the list.

**Edit**, **Delete**, **Up** and **Down** manage the list.

## Running the show

The panel shows the cue that played last (*Now*) and the one GO will fire (*Next*) with its
script reference and its note.

- **GO**, or the **Space bar** (the key can be changed in the settings; it is only taken
  while the project has cues), fires the next cue and moves on.
- **Undo GO** (or **Backspace**, also changeable) takes back the last GO: what that cue
  started stops with a short fade, what it still had to start is cancelled and the cursor
  goes back to it, ready to fire again. It cannot bring back a sound that the cue had
  stopped, and it only works for the last GO: moving the cursor makes it final.
- A cue set to follow another one starts by itself, and the panel says so. Pressing GO
  meanwhile fires it at once.
- **Back** and **Skip** move the cursor without playing anything, and a **double-click**
  on a cue puts the cursor on it: use them for rehearsals or when the actors skip a page.
  Moving the cursor also cancels a cue that was about to start by itself.
- **Fade all** brings every sound down over the duration set in the settings (3 s by
  default), even sounds marked *Keep playing*: for a blackout or an interval.

*Stop all* (Escape) also cancels the cues that were about to start.

### Over the whole screen

![The cue list in full screen](images/en/cue-screen.png)

**Full screen** (or **F11**) shows the next cue in large type, with its line, its script
reference and its note, what is playing, and the cues that come after. The keys work as usual;
F11 again, or *Close*, goes back to the window.

### Rehearsals

**Resume here** starts again from the selected cue: everything stops, the cursor goes to that cue,
and the sounds without end that should be heard at that point (the rain started three cues
earlier, at the level the later cues left it) start at once. Sounds that have an end are not
started.

### A sound that calls the cues

A [marker](04-adjusting-a-sound.md#the-waveform-editor) in a sound can fire a cue when the sound
reaches it: a blackout on the last chord, always at the same place. The cue list then goes on
after that cue, but never back. If you fire the cue with GO first, the marker does not fire it
again.

A cue with the action *Finish the repeated part* lets a sound leave the part it repeats: the music
waits for the actors, and GO sends it to its ending.

## From and to a spreadsheet

Many stage managers prepare the list in a spreadsheet. **Import CSV…** reads a CSV file
(from Excel, LibreOffice or Google Sheets; the separator is found by itself) with the
columns *Number; Title; Script; Note; Starts; Wait; Cue line*. *Starts* is empty, `start` or `end`
(after the previous cue starts or ends) and *Wait* is in seconds; the header line is
optional. A cue whose number is already in the list gets the new text but keeps what it
does; the others are added at the end. The buttons of a cue are chosen afterwards with
**Edit**. **Export CSV…** writes the same table, so the list can be corrected in the
spreadsheet and imported again.

## On paper and by remote

**PDF…** exports the list as a table (number, cue, script, what it does, how it starts,
note) for the stage manager.

In the MIDI settings, *Cue list: GO*, *Cue list: undo GO*, *Cue list: back*, *Cue list: forward* and *Fade all*
can be linked to a pedal or a pad.
