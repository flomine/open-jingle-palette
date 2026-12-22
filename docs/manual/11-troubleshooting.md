# 11. Troubleshooting

English | [Français](11-troubleshooting.fr.md) | [Español](11-troubleshooting.es.md) | [Português (Brasil)](11-troubleshooting.pt.md) · [Contents](README.md) · Previous: [Using it in the theatre](10-theatre.md) · Next: [Projects](12-projects.md)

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

## macOS will not open the app

The macOS version is in beta and is not signed by Apple. Right-click the app, choose
**Open**, then confirm. If macOS says the app is damaged, run
`xattr -dr com.apple.quarantine "/Applications/Open Jingle Palette.app"` in the Terminal.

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

## Reporting a problem

The program keeps a **log file** that helps to find the cause of a problem. It records the
version, the system, the audio and MIDI devices, and the useful events: sounds that cannot
be found or played, projects opened and saved, failed measurements, a stream that
stops, and the error messages of Qt and FFmpeg. Nothing is ever sent anywhere: you decide
whether to share it. Your home folder is written as `~` in it.

- The log is `openjp.log`, in the `logs` folder next to the palettes (see the table
  above). The last three runs are kept as `openjp.1.log`, `openjp.2.log` and `openjp.3.log`.
- In **About**, **Open the log folder** shows it, and **Copy the diagnostic information**
  copies the version, the system and the last lines of the log, ready to paste in a report.
- A log that does not end with *Closed normally* belongs to a run that was cut short
  (a crash, or the computer was switched off).
- To find a problem that happens during a show, tick **Detailed log (every press of a
  button)** in the [settings](08-settings.md) beforehand: every button pressed is then
  written too. Untick it afterwards, the file grows faster.

## Still stuck?

Open an [issue](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml),
in English or in French, with your version (shown in **About**) and your system, and paste the diagnostic
information copied from **About**.
