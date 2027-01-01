# Limber

A guided 3-minute movement break you can do sitting at your desk, for Omarchy.

Limber is at an early stage. All four routines work from start to finish; the package is still to come. See [the requirements](docs/PRD.md) and [the backlog](docs/progress/BACKLOG.md).

Limber offers general movement breaks, not medical advice. No clinician has reviewed it.

## Shortcuts

| Key | Action |
|---|---|
| Space | Start, pause or resume |
| 1, 2, 3, 4 | Choose a routine |
| Left, Right | Previous or next exercise |
| Escape | End the session |
| M | Mute or unmute the tones |
| A | Switch between animation and still pictures |
| ? | Show or hide the help: shortcuts, safety note and sources |
| Up, Down | Scroll the help |
| Q | Quit |

## Start a routine directly

`limber start <routine>` opens Limber and starts that routine, so you can use it in a script or bind it to a key.

| Command | Routine |
|---|---|
| `limber start neck` | Neck and shoulders |
| `limber start wrists` | Wrists |
| `limber start back` | Back |
| `limber start desk` | Desk reset |

The first time, the safety note still comes first. `limber --help` lists the routines too.

## Your history

Limber keeps the sessions you finish or end early in `~/.local/share/limber/sessions.json`, and nowhere else. Delete that file to clear it.

## Development

```bash
bin/build        # build into build/
build/limber     # run it
bin/lint         # formatting and QML checks
bin/test         # build and run the tests
```

## Licence

MIT
