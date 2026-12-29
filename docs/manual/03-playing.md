# 3. Playing

English | [Français](03-playing.fr.md) | [Español](03-playing.es.md) | [Português (Brasil)](03-playing.pt.md) · [Contents](README.md) · Previous: [Filling a palette](02-filling-a-palette.md) · Next: [Adjusting a sound](04-adjusting-a-sound.md)

## Play and stop

- **Click** a button to play its sound. It starts immediately: the beginning of every
  sound is kept ready in memory.
- **Click again** to stop it (unless the modes below say otherwise).
- Several buttons can play at the same time.
- **Stop all** (key **Esc**) stops every sound at once. It does not stop the network
  stream.

From the keyboard, move between buttons with **Tab** and press **Space** or **Enter**.

## Pause

Right-click a playing button and choose **Pause**. The button blinks; click it (or
choose **Resume**) to continue where it stopped.

## The display

![The display](images/en/display.png)

The large countdown shows the time left of the last sound started. When that sound
ends, it shows the previous one still playing. A loop shows *LOOP* instead of a time.

Under the countdown, a thin bar shows how far the sound has played, with the elapsed and
total time (*0:03 / 0:07*) and, when several sounds are on air, how many. If the project has
a cue list, the left of the display shows the cue the next **GO** will start. Between the text and the countdown,
bars show the sound spectrum from the lows on the left to the highs on the right, in green,
yellow and red, with a mark that falls slowly behind each peak (it can be switched off in the
settings). The countdown
and the clock are drawn like a seven-segment display; a time format with letters (such as
AM/PM) uses the plain font.

A few seconds before the end (3 by default, see [chapter 8](08-settings.md)), the
display blinks red and the button gets a red outline: time to get the next sound ready.

## The modes

The five buttons at the bottom left change how buttons react. Their keyboard shortcut
is shown in their tooltip.

- **Auto mix** (key **M**): starting a sound fades out those already playing. The
  fade lasts 1.5 seconds by default (see [chapter 8](08-settings.md)). Useful on air
  to chain jingles; often left off in the theatre, where an ambience and an effect play
  together.
- **Auto repeat** (key **R**): clicking a playing button restarts it from the beginning
  instead of stopping it.
- **Touch play** (key **H**): the sound plays only while the button is held down, like
  a bell push. Auto repeat and touch play exclude each other.
- **Assign** (key **A**): the next click chooses the file of a button
  (see [chapter 2](02-filling-a-palette.md)).
- **Pre-listen** (key **P**): the buttons play in the headphones only, and nothing is sent on
  air. The sounds already on air carry on. Click the button again to stop it, and press **P**
  again to go back to normal. **Pre-listen** in the menu of a button does the same for one
  sound. The headphones are chosen in the **Outputs** tab of the settings, on the last line.

Each button can also have its own mode, whatever these buttons say
(see [chapter 4](04-adjusting-a-sound.md)).

## Volume

The **Volume** slider sets the level of the main output. It does not change the
individual volume of the buttons, nor the auxiliary output
(see [chapter 8](08-settings.md)).

## The music of another program

**Music ⏯** pauses the music player of the computer (Spotify, VLC, a web browser…) and
resumes it, like the media key of a keyboard: stop the waiting music, play your jingles, and
start it again. It does not choose a track or change its volume. On Linux the players that
are playing are paused; on Windows the media key is sent, to the player that Windows chooses.
The button is not available on macOS, and can be hidden in the **Features** tab of the
settings. A MIDI pad can be linked to it.

On Ubuntu, a Firefox installed as a snap refuses a program started from the file manager. The button then passes its request through the session manager of the system (`systemd-run`), only to read whether the player is playing and to pause or resume it.

## Several outputs

![The Outputs tab of the side panel](images/en/tab-outputs.png)

A sound can go to another loudspeaker than the others: a telephone that rings on stage, rain
in the monitors. Set up the outputs in the settings ([chapter 8](08-settings.md)), then choose
**Output** in the menu of a button and tick one or several of them. A small arrow with the
number of the output appears on the button. A button left on *Main output* plays as before.

A [group](13-linked-sounds.md) and a [cue](14-cue-list.md) can choose the outputs too; the
choice of the cue comes before that of the group, which comes before that of the button.

The **Outputs** tab of the side panel shows a level meter and a volume for each output,
headphones included.
