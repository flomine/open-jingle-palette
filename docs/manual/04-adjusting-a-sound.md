# 4. Adjusting a sound

English | [Français](04-adjusting-a-sound.fr.md) | [Español](04-adjusting-a-sound.es.md) | [Português (Brasil)](04-adjusting-a-sound.pt.md) · [Contents](README.md) · Previous: [Playing](03-playing.md) · Next: [Palettes and hot jingles](05-palettes-and-hot-jingles.md)

All these settings belong to one button and are saved with the palette.

## Volume and effects

Right-click a button and choose **Volume and effects…**:

![The volume and effects window](images/en/effects.png)

The volume is at the top of the window; the effects are in tabs (*Tone*, *Space*, *Dynamics*, *Distortion*, *Pan and
fades*, *Speed*, *Playback*).

- **Preset** (under the volume): *Telephone*, *Behind a door*, *Megaphone*, *Cathedral* or
  *Small room*. A preset replaces the equalizer, filters, compressor, limiter, distortion, bit
  crusher, reverb and echo with ready-made settings, which you can then adjust. Volume, pan,
  fades, speed and the *Playback* settings are kept. **Cancel** undoes it.
- **Volume**: from −40 to +12 dB; 0 dB leaves the file as it is.
- **Tone** tab, **Equalizer**: seven bands from 63 Hz to 16 kHz, ±12 dB each. **Flat** resets them.
- **Pan and fades** tab:
  - *Pan* moves the sound to the left or to the right (0 is the centre and leaves the
    sound as it is);
  - *Stereo width*: 100 % leaves the sound as it is, 0 % (*Mono*) mixes both sides together, to
    check how the sound is heard on a mono receiver, and up to 200 % widens it;
  - *Fade in* makes the sound rise from silence when it starts, and *Fade out* makes it
    fall to silence before its end, from 0 to 30 seconds. A looped sound only fades in
    the first time and never fades out;
  - *Curve* is the shape of the fades: *Linear*, *Logarithmic* (quick at first, then
    slow, close to the way the ear hears) or *S-curve* (slow at both ends).
- **Tone** tab, **Filters**: a *high-pass* filter cuts the low sounds (a thin, distant voice,
  like a telephone or a walkie-talkie) and a *low-pass* filter cuts the high sounds (a muffled
  sound, as if heard from the next room). Each has a frequency (high-pass: 20 Hz to 2 kHz,
  low-pass: 500 Hz to 20 kHz) and is *Off* at the end of its slider. The slope is steep, 24 dB
  per octave, and both can be used together to keep only a band.
- **Dynamics** tab, **Compressor**: it lowers the sound when it goes above the *Threshold*, which
  evens out the level of a spoken jingle or an ambience. *Ratio* is how strongly (4:1 turns
  4 dB above the threshold into 1 dB), *Attack* how fast the sound is lowered, *Release* how
  fast it comes back, and *Make-up gain* raises the whole sound afterwards. It is off when the
  threshold is at the right end. Both channels are lowered together, so the stereo image does
  not move.
- **Dynamics** tab, **Limiter**: nothing goes above the *Ceiling*. It acts at once, so no peak
  gets through, and is the last thing in the chain, after the reverb. It is off at the right
  end.
- **Distortion** tab, **Distortion**: *Drive* (0 % turns it off) amplifies the sound and rounds
  it off, like a saturated amplifier or a damaged loudspeaker.
- **Distortion** tab, **Bit crusher**: *Bit depth* and *Sample rate* make the sound coarser, like
  an old digital device or a robot voice. Both are off at the right end. It comes before the
  compressor in the chain.
- **Space** tab, **Reverb**: *Amount* (0 % turns it off), *Room size* and *Damping*.
- **Space** tab, **Echo**: *Amount* (0 % turns it off), *Echo time* (20 ms to 1.5 s, the time
  between the sound and its echo) and *Repeats* (how much of each echo comes back, up to
  90 %: the more, the longer the echo lasts). Each echo is softer than the one before.
- **Speed** tab:
  - *Tempo* makes the sound faster or slower without changing its pitch;
  - *Pitch* makes it higher or lower, in semitones, without changing its tempo;
  - *Rate* changes both together, like a turntable.

  Countdowns show the real playing time, speed included.
- **Playback** tab, **Reverse**: plays the sound from its end to its start. The sound is kept in
  memory while it plays, so this works for files of up to 3 minutes, not for a stream. The
  change is heard at the next play.
- **Playback** tab, **Seamless loop**: *Crossfade* mixes the end of a looped sound into its
  start, so the join cannot be heard (useful for ambiences and music beds). Each loop becomes
  shorter by the crossfade, which is limited to a third of the sound. It only acts on a button
  that loops, and is off at the left end.
- **Playback** tab, **Random variation**: *Pitch* (up to ± 3 semitones) and *Volume* (up to ± 6 dB)
  change by a random amount at each play, so a sound that is repeated, such as footsteps or
  applause, does not sound exactly the same every time. Both are off at the left end.

Changes are heard immediately while the sound plays; speed changes take about one
second. **Play / Stop** plays the button without leaving the window. **Reset all**
returns to the original sound, **Cancel** forgets the changes, **OK** keeps them.

With **Show the volume of each button in % instead of dB** (Settings), the slider works in
percent of the original level instead: 100 % is 0 dB, 50 % is about −6 dB, up to 400 %.

Buttons with a volume show **dB** (or **%**), buttons with effects show **FX**.

## The waveform editor

![The waveform editor](images/en/waveform.png)

**Waveform…** in the button menu shows the shape of the sound and lets you set
everything by eye instead of typing seconds:

- the **start** (green) and **end** (red) markers cut the beginning and the end: what is
  outside is dimmed. Dragging the end to the very end of the file means "play to the end";
- the **offset** marker (yellow, lower half) sets the delay of the first playback;
- the **fade in** and **fade out** markers (blue, upper half) set the fades, and the
  curve chosen in *Volume and effects…* is drawn over the waveform;
- the mouse **wheel** zooms around the pointer, **Shift + wheel** scrolls, and the buttons
  under the waveform zoom in or out, show the whole sound or only the part that is played.

Under the waveform:

- **Repeat a part of the sound** adds two violet markers. What is between them is played as many
  times as you say, then the sound goes on. With **0**, it is repeated until something ends it:
  a cue or a group with the action *Finish the repeated part*, or the same line in the menu of
  the button. The part being played is finished first, so the music stays in time. An
  introduction can last as long as the actors need, then the ending follows. The repeated part
  takes the place of *Loop*;
- **Add a marker** puts a marker where the sound is playing. Give it a time, a name and the
  **cue it fires**: when the sound reaches it, that cue of the [cue list](14-cue-list.md) starts
  by itself. A marker without a cue is only a reference mark.

*Play / Stop* stops the sound if it is being heard; otherwise it plays the button in the headphones if they are set up
([chapter 8](08-settings.md)), on the main output otherwise; every change is heard at once, and a
white cursor follows the playback. *Cancel* puts back the previous values. The waveform
is only available for local files.

## Start position

**Start position…** skips the beginning of the sound: silence, a count-in, a long intro.
Enter the number of seconds. While the sound plays, the menu also offers
**Start here**, which takes the current position.

Loops come back to the start position, not to the beginning of the file. The button
shows **CUE**.

## End position

**End position…** cuts the end of the sound: a long tail, silence, an unwanted outro.
Enter the number of seconds, counted from the beginning of the file (0 plays to the
end). While the sound plays, the menu also offers **Stop here**, which takes the
current position. It takes effect the next time the sound starts. Loops also come
back to the start when they reach the end position.

## Offset

**Offset…** starts the sound a little later than its start position, only the first
time. It is separate from the start position so that loops keep using the whole trimmed
region: the first playback begins after the offset, then every loop goes back to the
start position. For example, with a start position of 2 s and an offset of 1 s, the
sound begins at 3 s, and loops return to 2 s.

## The volume slider

Each button carries a thin volume slider along its right edge, with a padlock above it.
It is **locked** at first, so that a stray touch or wheel movement never changes a
level during a show: a click on a locked slider simply plays the button. **Right-click
the slider** to unlock it (the padlock opens and the handle lights up), then drag it or
use the mouse wheel over it (half a decibel per notch); the line marks 0 dB, the
original level. Right-click again to lock it. The slider changes the same volume as
*Volume and effects…*. It can be hidden in the settings.

## Normalising the level

Sounds come from everywhere and rarely have the same loudness. **Normalise level** (in
the button menu) brings the sound to a common target, measured the way broadcasters do
(EBU R128, in LUFS), on top of the button's own volume. The first time, the program
measures the file in the background (the status bar shows the progress) and keeps the
result in the library, so the next starts are instant. The button shows **LU** while it
is normalised.

To do it for a whole palette at once, use **Normalise the palette** in the *Palettes*
tab; click it again to switch normalisation off. The target is set in the settings
(−23 LUFS by default, the European broadcast standard). A silent file, or one that
cannot be read, is left unchanged.

## Loop

**Loop** (in the menu) plays the sound again and again until it is stopped: ideal for
ambiences and music beds. The button shows **⟳** and the display shows *LOOP*.

## Several sounds on a button

![The sounds of a button](images/en/sound-list.png)

**Several sounds…** in the button menu puts more than one sound on the button. A press then:

- **plays them all, one after the other**: a playlist, for the music before the show or during
  the interval. **Crossfade** overlaps the end of each sound and the beginning of the next one;
  at *None* they follow each other without a hole. With *Loop*, the list starts again after the
  last one. The fade in and the fade out of the button are those of the whole list;
- or **plays one of them, drawn at random**, never the same twice in a row: footsteps, knocks or
  laughs that do not sound like a recording. With *Loop*, the sound that was drawn is repeated.

The volume, the effects and the outputs of the button are for all its sounds; the start, the end,
the offset, the repeated part and the markers belong to the first. *Normalise level* measures each
sound. A file that is missing or cannot be read is skipped. The button shows **♫** (**?** for a
random draw) with the number of sounds, and the display names the one that plays.

## Play mode

**Play mode** gives the button its own behaviour, whatever the main mode buttons say:

![The play mode menu](images/en/play-mode-menu.png)

- **Follow the main buttons** (default): auto repeat and touch play decide.
- **Press again to stop** (badge **STOP**).
- **Press again to restart** (badge **REP**).
- **Play while held down** (badge **HOLD**): for a sound that must last exactly as long
  as a gesture.

**Keep playing (ignore presses and auto mix)** (badge **KEEP**) protects a sound: a
second press does nothing and auto mix does not fade it. Only **Stop** in its menu,
**Stop all** or the end of the sound stop it. Useful for an ambience that must survive
the effects played over it.
