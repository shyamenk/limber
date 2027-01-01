# Limber

A guided 3-minute movement break you can do sitting at your desk, for Omarchy.

Limber is at an early stage. All four routines work from start to finish; the `limber start` command and the package are still to come. See [the requirements](docs/PRD.md) and [the backlog](docs/progress/BACKLOG.md).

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
