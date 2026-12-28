# 13. Linked sounds

English | [Français](13-linked-sounds.fr.md) | [Español](13-linked-sounds.es.md) | [Português (Brasil)](13-linked-sounds.pt.md) · [Contents](README.md) · Previous: [Projects](12-projects.md) · Next: [The cue list](14-cue-list.md)

> The **Groups** tab and the *Group* menu of the buttons can be hidden: if they are missing, tick *Linked sounds* again in **Settings → Features** (see [chapter 8](08-settings.md)). Groups already in the project keep working.

Some effects are made of several sounds: thunder, rain two seconds later, a door slamming
at five. A **group** links the buttons of such a scene so that one press starts all of
them, each at the right moment.

## Making a group

1. Right-click a button and choose **Group › New group…**; give the group a name.
2. Right-click the other buttons of the scene and choose **Group** then the name of the
   group. Buttons of other palettes and hot jingles can join the same group.

Every button of a group shows the name of the group at its bottom left. The **Groups** tab
of the side panel lists the groups with their number of buttons, and has *Start*, *Stop*,
*New*, *Rename* and *Delete* (deleting a group keeps its buttons and their sounds).

**Outputs…** in the same tab sends all the sounds of the group to chosen
[outputs](03-playing.md#several-outputs) when the group is started, whatever the buttons say.

## What each button does

**Group › Role in the group…** sets what a button does when the group starts:

- **Play**: the sound starts after its **delay** (0 means at once). Its volume can be raised
  or lowered for this group (*volume added to its own*) without touching the button.
- **Stop**: the sound is stopped, for example a calm ambience.
- **Fade to a level**: the sound goes down (or up) to a level, relative to its own volume,
  over a **fade time**: an ambience down to −12 dB under the thunder.
- **Fade out and stop**: the sound fades out, then stops.
- **Restart**: the sound starts again from its beginning.
- **Finish the repeated part**: a sound that [repeats a part](04-adjusting-a-sound.md#the-waveform-editor)
  plays it to its end once more, then goes on.

Each button keeps its own effects, start position and fades. Sounds that were started by
a group but whose button is set to *Keep playing* are not stopped by the group.

## Starting and stopping

Pressing any button whose role is **Play** starts the whole group. Pressing one again while
the group is running stops it: the sounds that play stop, and those still waiting for their
delay are cancelled. The *Stop all* button stops groups too. A button that does something
else than play (stop, fade, restart) is not a trigger: pressing it behaves like any
other button. In *Play while held down* mode a button works alone.

With *Auto mix* on, starting a group fades out the sounds that are not part of it.

Copying a button, duplicating a palette or importing palettes does not copy group
membership: a copy is a new button, not another member.

## Ducking: a voice over a music bed

Ducking lowers the other sounds while a sound plays, then lets them come back. It does not
need a group: right-click the button of the **voice** and choose **Ducking…**.

- **Lower by**: how far the other sounds go down, in dB (−12 dB by default).
- **Going down** and **Coming back**: how long the other sounds take to go down when the
  voice starts and to return when it ends.
- **Lowers**: all the other sounds (the stream included), only those of the same
  palette, or only the members of a group you choose. The group is the way to say exactly
  which sounds are music beds. Deleting the group removes that choice.

Pause or fade out the voice and the others come back. A sound that is started while the
voice plays starts already lowered. The sounds that duck are never lowered themselves, so
two voices do not lower each other. Ducking is kept with the button, in its palette or
project, and a small badge shows which buttons duck.
