# Limber

A guided 3-minute movement break you can do sitting at your desk, for Omarchy.

![Limber guiding the overhead reach](docs/screenshot.png)

Limber is at an early stage. All four routines work from start to finish; the package is still to come. See [the requirements](docs/PRD.md) and [the backlog](docs/progress/BACKLOG.md).

Choose a routine and press Space. Limber moves from one exercise to the next by itself: a figure shows each movement, and a soft tone tells you when to hold and when to release. It works offline, without an account.

## Safety

Limber offers general movement breaks, not medical advice. No clinician has reviewed it. Move gently, and stop if you feel pain, dizziness, numbness or tingling. If you have an injury, a medical condition or recent surgery, ask a health professional first.

Sit on a stable chair with both feet flat on the floor. If it has wheels, lock them or use another chair.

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

## Sources

Every exercise comes from published guidance. Press `?` in Limber to see which exercises each source covers. None of these organisations has reviewed or endorsed Limber.

- [Posturite, *Workstation Exercises*, hosted by Queen Margaret University](https://www.qmu.ac.uk/media/8d8921c66873812/workstation-exercises.pdf)
- [Vanderbilt Health, *Simple desk stretches for back, neck and shoulder pain*](https://my.vanderbilthealth.com/?p=40626)
- [Kaiser Permanente, *Wrist: Exercises*](https://healthy.kaiserpermanente.org/health-wellness/health-encyclopedia/he.Wrist-Exercises.ad1518)
- [NHS, *Sitting exercises*](https://www.nhs.uk/live-well/exercise/sitting-exercises/)
- [British Heart Foundation, *Chair-based exercises*](https://www.bhf.org.uk/informationsupport/heart-matters-magazine/activity/chair-based-exercises)
- [UC Santa Cruz, *Stretching exercises*](https://ehs.ucsc.edu/?p=1804)
- [University of Florida, *Office ergonomics*](https://www.ehs.ufl.edu/wp-content/uploads/2025/10/EHS-Office-Ergonomics-Pamphlet_2025.pdf)
- [CCOHS (Canada), *Stretching at the workstation*](https://www.ccohs.ca/oshanswers/ergonomics/office/stretching.html)
- [Boston University, *Computer workstation stretches*](https://www.bu.edu/ehs/residential-safety-home/residential-safety-programs-services/industrial-hygiene/ergonomics-2/computer-workstation-ergonomics/computer-workstation-stretches/)
- [Virginia Tech, *Ergonomics*](https://healthcenter.vt.edu/content/dam/healthcenter_vt_edu/assets/docs/Ergo.pdf)

## Development

```bash
bin/build        # build into build/
build/limber     # run it
bin/lint         # formatting and QML checks
bin/test         # build and run the tests

# install for your user, in the app launcher too
cmake --install build --prefix ~/.local
```

## Licence

MIT
