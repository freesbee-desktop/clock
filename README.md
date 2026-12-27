# Clock

World clocks, alarms, stopwatch, and timer for the [Freesbee](https://github.com/freesbee-desktop/freesbee) desktop.

![Clock screenshot](docs/screenshots/clock.png)

## Features

- **World Clock:** your local time and the cities you add, from the time zone
  database on your computer (no network). Each city has an analog dial that
  turns dark at night and shows how far ahead or behind it is. Times can be
  24-hour or 12-hour.
- **Alarms:** one-time or on chosen weekdays, with a label. When one goes
  off, Clock shows a banner with **Snooze (+9 min)** and **Dismiss**, and a
  desktop notification that gets through Do Not Disturb. Alarms ring only
  while Clock is open; one missed while the computer slept rings on waking.
- **Stopwatch:** laps, with the fastest and slowest highlighted.
- **Timer:** presets from 1 to 45 minutes, +1 min, any `HH:MM:SS` duration,
  or straight from the terminal (`freesbee-clock --timer 25m`). It counts
  from the clock, so it ends on time even if the computer slept meanwhile.
- Follows the light and dark themes, speaks Brazilian Portuguese, and opens
  its Help with `F1`.

## Building

### FreeBSD 15

```sh
pkg install cmake ninja git pkgconf qt6-base qt6-declarative qt6-tools
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To build against local checkouts of Freesbee and Mahina:

```sh
cmake -B build -G Ninja \
  -DFETCHCONTENT_SOURCE_DIR_FREESBEE=/path/to/freesbee \
  -DFETCHCONTENT_SOURCE_DIR_MAHINA=/path/to/mahina
cmake --build build
```

## Usage

```sh
./build/freesbee-clock                       # Open World Clock
./build/freesbee-clock --timer 25m           # Start a 25-minute countdown immediately
./build/freesbee-clock --tab stopwatch       # Open directly on Stopwatch (world|alarms|stopwatch|timer)
./build/freesbee-clock --demo --dark         # Offline deterministic demo mode
```

## Shortcuts

- `Ctrl+1` — World Clock
- `Ctrl+2` — Alarms
- `Ctrl+3` — Stopwatch
- `Ctrl+4` — Timer
- `Ctrl+N` — Add City / New Alarm / Custom Timer
- `Space` — Start / Pause (Stopwatch or Timer)
- `L` — Lap (Stopwatch)
- `R` — Reset (Stopwatch or Timer)
- `F1` — Open Help
- `Ctrl+Q` — Quit

## Changelog

See [CHANGELOG.md](CHANGELOG.md).

## Security

> [!IMPORTANT]
> Please do not report security problems in public issues: email
> security@freesbee.dev instead. See [SECURITY.md](SECURITY.md).

## License

BSD-2-Clause. See [LICENSE](LICENSE).
