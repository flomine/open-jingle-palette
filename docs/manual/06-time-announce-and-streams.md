# 6. Time announce and streams

English | [Français](06-time-announce-and-streams.fr.md) | [Español](06-time-announce-and-streams.es.md) | [Português (Brasil)](06-time-announce-and-streams.pt.md) · [Contents](README.md) · Previous: [Palettes and hot jingles](05-palettes-and-hot-jingles.md) · Next: [MIDI control](07-midi.md)

> The **Time** and **Stream** tabs can be hidden: if one is missing, tick it again in **Settings → Features** (see [chapter 8](08-settings.md)).

## Time announce

The time announce plays a time signal at a precise moment, for example the six pips
before the news on the hour, optionally followed by a jingle.

![The Time tab](images/en/tab-time.png)

In the **Time** tab:

1. **Signal at minute:second**: when the signal starts, every hour. With the built-in
   pips, keep *59:55*: the long pip falls exactly on the hour.
2. **Time signal**: **Built-in** (six pips) or **Choose…** any sound.
3. **Jingle after the signal** (optional): click **Pick a button** (key **C**), then the
   button of the jingle. **None** removes it. **Jingle delay** sets how many seconds
   after the start of the signal it begins.
4. **Repeat every hour**: otherwise the announce plays once.
5. **Fade out the stream**: fades the network stream out when the signal starts.

Then click **Time announce** (key **N**): it turns blue and shows *Ready for* the time
of the next signal. The display shows it too. Click again to cancel.

If the computer was asleep at the planned time, the signal is not played late: the
program waits for the next hour.

## Network streams

The **Stream** tab plays an Internet radio or any audio stream (HTTP, HTTPS, Icecast,
Shoutcast…).

![The Stream tab](images/en/tab-stream.png)

Type or paste the address (key **L** goes to the field) and click **Play the stream**.
The status below shows *Connecting…*, *Playing* or the reason of a failure. The last
addresses used are kept in the list.

The stream is not stopped by **Stop all**, and auto mix does not fade it: it is meant
to run in the background, for example to relay a network programme between your own
jingles.
