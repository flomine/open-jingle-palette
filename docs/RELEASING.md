# Releasing a version

English | [Français](RELEASING.fr.md) | [Español](RELEASING.es.md) | [Português (Brasil)](RELEASING.pt.md)

A version is published only when the automatic checks and the manual ones below pass.

## 1. Automatic checks

On Linux, with what is needed to [build](BUILDING.md):

```sh
tools/release_tests.sh vX.Y.Z
```

It builds from nothing, refuses compiler warnings, runs every test, checks the versions,
translations, documentation and website, then plays the program on virtual sound cards.
The sound of the computer is not touched.

## 2. What the user scenarios cover

They drive the whole window with the mouse and the keyboard, and listen to what reaches the
sound card ([tests/tst_scenarios.cpp](../tests/tst_scenarios.cpp)):

- building a show by dragging files, and finding it again after a restart;
- several sounds together, auto mix, touch play, master volume;
- changing palette and playing hot jingles while a sound is on air;
- quitting while a sound is on air;
- running a play from the cue list, and taking back a GO;
- show mode;
- a list of sounds on one button, a repeated part released by a cue, a marker that fires a
  cue, resuming a rehearsal, the cue list on the full screen;
- pre-listening in the headphones while a sound is on air;
- stopping the sound on air with Play / Stop in its editor;
- a missing sound file;
- every change made from the menu of a button, then undo and redo;
- effects kept with OK and forgotten with Cancel, the waveform editor;
- the grid and the palettes, a sound on air that cannot be removed;
- a long session of editing made of random actions;
- sounds loading into memory while buttons change;
- a sound card unplugged and plugged back during the show;
- several sounds added to a button, a repeated part and a marker set in the waveform editor,
  then Cancel, OK, undo and redo;
- pre-listening to a sound with a marker: nothing goes on air;
- sound files from 8 to 192 kHz, a list holding a damaged file and a missing one;
- a sound card unplugged in the middle of a crossfade, and an evening of random actions on
  every kind of button with the card pulled out now and then;
- a long series of hasty clicks and keys.

A MIDI controller has its own test ([tests/tst_midi.cpp](../tests/tst_midi.cpp)), as do the
sound cards ([tests/tst_devices.cpp](../tests/tst_devices.cpp)).

## 3. Manual checks

No test hears, looks or clicks like a person. Before publishing, check:

- [ ] a real sound card: the sound is clean, no click or dropout;
- [ ] a real MIDI controller;
- [ ] Windows: installer and portable version, one show played from start to end;
- [ ] macOS: the application starts and plays;
- [ ] the AppImage from a USB key;
- [ ] the window on a small screen and on a high-density screen;
- [ ] the new features of the version, on each system.

## 4. Publish

Write `docs/release-notes/vX.Y.Z.md`, run the automatic checks again with the tag, then push
the tag. GitHub builds every package, starts each one with `--self-test` on a clean machine
and publishes the release only if all of this passes.
