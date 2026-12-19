# 11. Troubleshooting

English | [Français](11-troubleshooting.fr.md) · [Contents](README.md) · Previous: [Using it in the theatre](10-theatre.md) · Next: [Projects](12-projects.md)

## No sound

- Look at the message at the bottom of the window. *No audio device could be opened;
  running without sound* means that no output works: check that the sound card is
  connected and not used exclusively by another program, then choose it again in
  **Settings → Output device**.
- Check the main **Volume** slider, the volume of the button (**Volume and effects…**)
  and the volume of the system.
- With a USB sound card connected after the program started, choose it in the settings.

## A button is red

- **file not found**: the file was moved, renamed or deleted. Right-click the button and
  choose **Assign a file…** to locate it again. The full path expected is shown at the
  bottom of the button menu.
- **cannot be played**: the file exists but cannot be decoded. Hover the button to see
  the reason, and try to convert the file to WAV or MP3.

## The stream does not play

- Check the address in a web browser or another player.
- *Connection failed* is followed by the reason given by the server. Some stations need
  the exact address of the stream (often ending in `.mp3`, `.aac` or `/live`), not the
  address of their website.

## MIDI does nothing

- Connect the controller before opening the MIDI window, then choose it in
  **MIDI input**.
- Press a pad while the MIDI window is open: if nothing is *Received*, the controller is
  not seen by the system. On Windows, close the other programs that may use it.
- While the MIDI window is open, the controller does not play anything: close it.

## Windows warns about the installer

The installer is not signed yet, so Windows SmartScreen shows *Windows protected your
PC*. Click **More info**, then **Run anyway**.

## The AppImage does not start (Linux)

- Make it executable: `chmod +x OpenJinglePalette-*.AppImage`.
- If an error mentions FUSE, install it (`libfuse2` on most distributions, `libfuse2t64`
  on Ubuntu 24.04) or start the AppImage with `--appimage-extract-and-run`.

## The language did not change

The language chosen in the settings is applied at the next start.

## Start from scratch

The palettes and the settings are kept here:

| What | Linux | Windows |
|------|-------|---------|
| Palettes | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Settings | `~/.config/OpenJinglePalette/OpenJinglePalette.conf` | Registry, `HKCU\Software\OpenJinglePalette` |

Close the program and rename these files (do not delete them, they can be useful to
report a problem): it starts again as on the first day.

## Still stuck?

Open an [issue](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml),
in English or in French, with your version (shown in **About**) and your system.
