# Security

## Reporting a problem

Please do not report security problems in public issues or pull requests.
Write to **security@freesbee.dev** instead, with what you found, how to
reproduce it, and the Clock version or commit. You will get an answer within
a week. Once a fix is out, the problem is described in the release notes, with
credit to you if you want it.

Freesbee is a one-person project for now: there is no bug bounty.

## Supported versions

Only the latest release, and the `main` branch, get security fixes.

## Threat model and boundaries

`freesbee-clock` runs as an unprivileged user application with zero network
access and no shell execution.

- **100% offline time zones:** World Clock queries Qt's local IANA time zone
  database (`QTimeZone`) and validates every saved or searched time zone ID
  against `^[A-Za-z0-9_+\-/]+$` (blocking `..` and unknown zones).
- **Private local state:** cities, alarms, and timer preferences are stored
  under `$XDG_STATE_HOME/freesbee-clock/state.json` inside a `0700` directory,
  written atomically with `QSaveFile` at `0600` permissions, capped at 1 MiB
  on load, and refusing symbolic links on both load and save.
- **Plain-text rendering:** city names, alarm labels, and timer labels are
  stripped of control and bidirectional override characters and rendered
  exclusively with `Text.PlainText`.
- **External links:** the About dialog opens links strictly over `https://`
  with a non-empty host, no embedded credentials, and no control characters.
