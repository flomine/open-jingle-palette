# 7. MIDI control

English | [Français](07-midi.fr.md) | [Español](07-midi.es.md) | [Português (Brasil)](07-midi.pt.md) · [Contents](README.md) · Previous: [Time announce and streams](06-time-announce-and-streams.md) · Next: [Settings](08-settings.md)

> The **MIDI** button can be hidden: if it is missing, tick MIDI again in **Settings → Features** (see [chapter 8](08-settings.md)). While MIDI is hidden, the port is closed and no MIDI message does anything.

A MIDI keyboard, a pad controller or a mixing console with MIDI can play the buttons:
handy in a small booth, or to keep your eyes on the stage.

![The MIDI window](images/en/midi.png)

## Set up a controller

1. Connect the controller, then click **MIDI** at the bottom of the window.
2. Choose it in **MIDI input**. The window confirms it is listening; pressing a pad
   shows what was received.
3. In the table, select an action, click **Learn** (or double-click the action), then
   press the key, pad or button to use. The next action is selected automatically, so a
   whole row of pads is learned in a few seconds.
4. **Clear** removes the selected link, **Clear all** removes all of them.
5. Click **OK** to keep the links.

## What can be controlled

- **Button 1** to **Button 30**: the buttons of the palette shown
- **Hot jingle H1** to **H12**
- **Stop all**, **Next palette**, **Previous palette**
- **Auto mix**, **Auto repeat**, **Touch play**, **Assign mode** and **Time announce**
  on/off

Releasing a pad acts like releasing the mouse button: with touch play (or a button in
*Play while held down* mode), the sound lasts as long as the pad is held.

Notes and controllers both work. A controller counts as pressed from value 64 upwards.

**Program change messages select the palette**: when checked, program 1 shows the
first palette of the list, program 2 the second, and so on.

## Good to know

- Connect the controller before opening the MIDI window, or choose it again in the list.
- The links are kept and the same input is opened at the next start.
- While the MIDI window is open, the controller does not play anything.
