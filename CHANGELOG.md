# Changelog

## Unreleased

- Build: built as C++20 (C++17 before), the standard Freesbee and its apps
  follow.

## 0.45.0

- New: first public release of Clock (`freesbee-clock`), with world clocks,
  alarms, a stopwatch and a timer:
  - **World Clock:** offline IANA time zone search, analog dials that turn
    dark at night, the offset from local time, and a 24-hour / 12-hour
    switch.
  - **Alarms:** one-time and weekday alarms that ring while Clock is open,
    with a critical desktop notification (shown even in Do Not Disturb) and
    Snooze (+9 min) / Dismiss. An alarm missed while the computer slept rings
    on waking.
  - **Stopwatch:** laps with the fastest and slowest highlighted, and the
    hundredths in the locale's format.
  - **Timer:** a progress ring, presets from 1 to 45 minutes, +1 min, custom
    `HH:MM:SS` durations, and `--timer` on the command line. It keeps time
    from the clock, so it ends on time even after the computer slept.
  - **Demo and translation:** `--demo` mode, Brazilian Portuguese, `F1` Help,
    and unit tests.
