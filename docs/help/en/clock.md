# Clock

Clock provides world clocks, alarms, a stopwatch, and a countdown timer for Freesbee.

## Sections

- **World Clock (`Ctrl+1`):** displays your local time alongside cities around the world using Qt's offline IANA time zone database. Analog dials automatically switch between light (day) and dark (night) faces. Click **Add City** (`Ctrl+N`) to search and add any city or time zone.
- **Alarms (`Ctrl+2`):** create one-time or repeating alarms with labels and weekdays. While Clock is open, an alarm shows a banner with **Snooze (+9m)** and **Dismiss**, and a desktop notification that gets through Do Not Disturb. An alarm missed while the computer slept rings when it wakes up. Clock plays no sound.
- **Stopwatch (`Ctrl+3`):** high-precision stopwatch with split laps highlighting the fastest and slowest laps automatically.
- **Timer (`Ctrl+4`):** focused countdown ring with quick presets (`1 min` to `45 min`), `+1 min` extension, and custom `HH:MM:SS` timers (`Custom…`). You can also start a timer directly from the terminal with `freesbee-clock --timer 25m`.

## Keyboard Shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+1` | World Clock |
| `Ctrl+2` | Alarms |
| `Ctrl+3` | Stopwatch |
| `Ctrl+4` | Timer |
| `Ctrl+N` | Add City / New Alarm / Custom Timer |
| `Space` | Start / Pause (Stopwatch or Timer) |
| `L` | Record Lap (Stopwatch) |
| `R` | Reset (Stopwatch or Timer) |
| `F1` | Open Help |
| `Ctrl+Q` | Quit |
