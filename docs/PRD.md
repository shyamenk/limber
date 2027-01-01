# Limber: Product Requirements

Status: requirements agreed on 2027-01-01. Changed the same day to seated only. The exercise list and chair wording are approved; see [Decisions made after the interview](#decisions-made-after-the-interview).

## Problem Statement

Developers and other people who work at a computer stay in one position for hours. They know they should move, but stretch instructions are usually a web page or PDF: they have to choose exercises, work out the movement from a single picture, and count the seconds themselves. Many of these instructions also promise more than the evidence supports.

## Solution

Limber is a free, open source desktop app for Omarchy that guides one movement break of about 3 minutes. Every exercise is done sitting at your desk. You open it, press Space, and follow a figure that moves into each position, holds it, and returns. Soft tones tell you when to hold and release, so you don't need to watch the screen. Every exercise shows the published source it came from.

Limber offers a guided movement break. It does not claim to treat or prevent pain.

## User Stories

### Starting

1. As a desk worker, I want to see four routines with their length, so that I can choose one that suits the time I have.
2. As a desk worker, I want the routine I did least recently to be preselected, so that I can start with one key and still cover every area.
3. As a keyboard user, I want to press 1, 2, 3 or 4 to choose a routine and Space to start, so that I never need the mouse.
4. As a terminal user, I want to run `limber start neck`, so that I can bind a routine to a key or script.
5. As a terminal user, I want a clear error and a list of valid names when I mistype a routine, so that I can correct it.

### During a session

6. As a user, I want the session to advance by itself, so that my hands stay free.
7. As a user, I want a 5-second gap showing the next pose and its cue, so that I can get ready.
8. As a user, I want the figure to move from the start to the hold position, so that I can see the movement and its speed.
9. As a user, I want the working area highlighted, so that I know where I should feel it.
10. As a user, I want one cue and one common mistake for each exercise, so that I can correct myself.
11. As a user, I want different tones for hold and release, so that I can look away from the screen.
12. As a user, I want each side counted separately, so that I don't lose track.
13. As a user, I want repeated exercises to show the current repetition and move in time with it, so that I keep a slow pace.
14. As a user, I want to pause, go back and skip, so that interruptions don't ruin the session.
15. As a user in a shared office, I want to mute the tones and have that remembered, so that I don't disturb others.
16. As a user who finds movement on screen uncomfortable, I want still start and hold pictures with an arrow, so that I can follow without animation.

### Safety and trust

17. As a new user, I want to read a short safety note before my first session, so that I know what Limber is and when to stop.
18. As a user, I want an exercise's warning beside its cue, so that I see it when it matters.
19. As a user, I want to see the source for each exercise, so that I can check it myself.
20. As a user, I want to be told that no clinician has reviewed Limber, so that I can judge how much to rely on it.

### History and privacy

21. As a returning user, I want one line saying how many sessions I finished this week, so that I get light encouragement without streaks.
22. As a user, I want my history kept only on my computer, so that my habits stay private.

### Fitting the desktop

23. As an Omarchy user, I want Limber to follow my theme, rounding and text size live, so that it looks like part of the desktop.
24. As a user, I want `?` to show every shortcut, the safety note and the sources, so that I can find help in one place.
25. As a translator, I want every string in one catalog, so that I can add a language without changing code.

## Implementation Decisions

### Modules

- **Exercise catalog:** data describing each exercise and routine. An exercise has an identifier, name, type, timing, sides, start pose, hold pose, highlighted area, cue, common mistake, optional warning, and source title and link. An exercise without a source fails the tests.
- **Session engine:** turns a routine into timed steps and reports the current step, time left, side and repetition. It takes its clock from outside so tests don't wait in real time.
- **Session log:** records the start time, routine and whether it finished. It is stored as `limber/sessions.json` under the user's XDG data directory and written atomically. A damaged log is renamed beside it, never deleted.
- **Figure:** draws a faceless person from joint angles and moves between two poses. Limbs are tapered, and the neck, shoulders and spine curve are distinct. Wrist exercises use a larger hand and forearm in the same style. Colours come from the theme, and the highlighted area uses the accent.
- **Window:** the home screen, session screen, first-launch safety note and help overlay.
- **Theme and Translator:** the shared Omarchy components from the scaffold.

### Behaviour

- There are two exercise types. **Hold** keeps a position for a set time. **Repeat** performs a set number of slow repetitions, each with a short hold.
- Each routine should take between 2 minutes 30 seconds and 3 minutes 30 seconds, gaps included.
- A session counts as finished when it reaches the end, even if an exercise was skipped.
- Routines that were never finished come first when choosing the least recent one; ties follow the displayed order.
- The weekly line counts finished sessions since the start of the current week in the user's locale. It is hidden when the count is zero.
- Limber makes no network requests, except that choosing a source link opens it in the browser.

### Shortcuts

| Key | Action |
|---|---|
| Space | Start the selected routine; pause or resume a session |
| 1, 2, 3, 4 | Choose a routine |
| Left, Right | Previous or next exercise |
| M | Mute or unmute |
| A | Switch between animation and still pictures |
| Escape | End the session and return home |
| ? | Shortcuts, safety note and sources; a running session waits |
| Up, Down | Scroll the help |
| Q | Quit |

The A and Escape keys were not discussed; they are proposed here because both actions need a key.

### First-launch safety note

> Limber offers general movement breaks, not medical advice. No clinician has reviewed it. Move gently, and stop if you feel pain, dizziness, numbness or tingling. If you have an injury, a medical condition or recent surgery, ask a health professional first.
>
> Sit on a stable chair with both feet flat on the floor. If it has wheels, lock them or use another chair.

### Exercises and sources

All exercises are seated and need only a chair. The source for shoulder rolls has the back supported; the others do not ask for a backrest. Timings are what the sources say, not yet Limber's final values.

| Routine | Exercise | Type | Source guidance | Seated in the source? |
|---|---|---|---|---|
| Neck and shoulders | Side neck stretch | Hold | Ear towards shoulder, slow count of 10, 3–5 times each side [1] | Not stated |
| | Shoulder rolls | Repeat | Up and backwards, 10 times [1] | Yes |
| | Chin tuck (strengthening) | Repeat | Glide head straight back without lifting chin, slow count of 10, 3–5 times [1] | Yes, or standing |
| | Shoulder-blade squeeze (strengthening) | Repeat | Hands behind head, 4–5 seconds, 3–4 times [2] | Yes |
| Wrists | Palm-up wrist stretch | Hold | Arm forward, palm up, fingers pointing down, 15–30 seconds, 2–4 times [3] | Not stated |
| | Back-of-forearm stretch | Hold | Arm forward, fingers pointing to the floor, other hand bends the wrist further, 15–30 seconds, 2–4 times [3] | Not stated |
| | Palms-together stretch | Hold | Palms together below the chin, lower the hands towards the waist, 15–30 seconds, 2–4 times [3] | Not stated |
| Back | Upper-body twist | Hold | Arms crossed, turn without moving hips, 5 seconds, 5 times each side [4] | Yes |
| | Side bend | Repeat | Lean to one side without moving hips, 6–8 times each side [5] | Yes |
| | Seated march (strengthening) | Repeat | Sit away from the backrest and lift one bent leg at a time, 5 lifts each leg [4] | Yes |
| Desk reset | Neck turn | Hold | Look over one shoulder, 5 seconds, 3 times each side [4] | Yes |
| | Arm across chest | Hold | Hold one arm just above the elbow and draw it across, 15–20 seconds each side [6] | Not stated |
| | Overhead reach | Hold | Fingers interlaced, palms up, straighten the arms, 10–20 seconds, 3 times [6] | Not stated |
| | Finger spread | Hold | Straighten and spread the fingers for 10 seconds, bend them, then spread again [6] | Not stated |
| | Ankle points | Repeat | One foot off the floor, point it away and flex it back, 8–12 times each foot [5] | Yes |

The chin tuck and shoulder-blade squeeze are counted as strengthening in this plan; their sources present them as stretches. The seated march works the hips and thighs, not the back directly.

1. Posturite, *Workstation Exercises*, hosted by Queen Margaret University: https://www.qmu.ac.uk/media/8d8921c66873812/workstation-exercises.pdf
2. Vanderbilt Health, *Simple desk stretches for back, neck and shoulder pain*: https://my.vanderbilthealth.com/?p=40626
3. Kaiser Permanente, *Wrist: Exercises*: https://healthy.kaiserpermanente.org/health-wellness/health-encyclopedia/he.Wrist-Exercises.ad1518
4. NHS, *Sitting exercises*: https://www.nhs.uk/live-well/exercise/sitting-exercises/
5. British Heart Foundation, *Chair-based exercises*: https://www.bhf.org.uk/informationsupport/heart-matters-magazine/activity/chair-based-exercises
6. UC Santa Cruz, *Stretching exercises*: https://ehs.ucsc.edu/?p=1804
7. University of Florida, *Office ergonomics*: https://www.ehs.ufl.edu/wp-content/uploads/2025/10/EHS-Office-Ergonomics-Pamphlet_2025.pdf
8. CCOHS (Canada), *Stretching at the workstation*: https://www.ccohs.ca/oshanswers/ergonomics/office/stretching.html
9. Boston University, *Computer workstation stretches*: https://www.bu.edu/ehs/residential-safety-home/residential-safety-programs-services/industrial-hygiene/ergonomics-2/computer-workstation-ergonomics/computer-workstation-stretches/
10. Virginia Tech, *Ergonomics*: https://healthcenter.vt.edu/content/dam/healthcenter_vt_edu/assets/docs/Ergo.pdf

Each Desk reset exercise was checked against at least one more source:

| Exercise | Other sources | Limber uses |
|---|---|---|
| Neck turn | 3–5 seconds, 3 times each side [7]; 8–12 turns each way [5] | 5 seconds, 3 times each side |
| Arm across chest | 10 seconds [7]; 5 seconds [8] | 10 seconds, once each side |
| Overhead reach | One arm at a time, 10–15 seconds, 2–3 times [9]; no time given [8] | 10 seconds, twice |
| Finger spread | Fist, then spread, 10–15 seconds, 2–3 times [9]; 3 seconds [10] | 10 seconds, twice |
| Ankle points | 2 sets of 5 each foot, leg straight [4]; no count given [8] | 8 times each foot |

Instructions are written in our own words, and the figures are our own drawings. Nothing is copied from these sources.

## Testing Decisions

Tests check what a user or caller can observe, not internal structure. There are two seams:

1. **The real window**, loaded offscreen with a controllable clock and temporary data directories, and driven with keys. It covers starting, session flow, pausing, skipping, muting, the safety note, the weekly line and preselection. The scaffold already has a window test to build on.
2. **The command line**, run as a separate process, covering `limber start` and its errors.

The exercise catalog also gets a data check: every exercise has a source, cue and both poses, and every routine fits the time range. The scaffold's theme, translator and string catalog tests stay.

Tests cannot judge whether the figure looks professional. That is checked by eye, in a light and a dark theme.

The quality gate for this project is a build with no compiler warnings, `qmllint` with no new warnings, and a passing `bin/test`.

## Milestones and acceptance criteria

### M1: Figure test

- [ ] The chin tuck and the palm-up wrist stretch animate from start to hold and back.
- [ ] Both can be shown as still start and hold pictures with an arrow.
- [ ] The figure's colours change with the theme, and it is readable in a light and a dark theme.
- [ ] The highlighted area is visible in both exercises.
- [ ] The owner approves the look. If not, Limber uses still pictures.

### M2: Session flow, with Neck and shoulders

- [ ] The home screen lists the routines with their length. Those not yet built are shown as unavailable.
- [ ] Space starts the selected routine, and it runs to the end without further input.
- [ ] A 5-second gap with the next pose and cue comes before each exercise.
- [ ] Space pauses and resumes without losing time; the arrows move between exercises.
- [ ] Hold and release play different tones; M mutes them, and the choice survives a restart.
- [ ] Exercises with two sides count each side separately.
- [ ] Repeated exercises show the current repetition.

### M3: Wrists, Back and Desk reset

- [ ] All exercises in these routines have poses, a cue, a common mistake and a source.
- [ ] Every routine lasts between 2:30 and 3:30.
- [ ] 1, 2, 3 and 4 select the matching routine.

### M4: Log, command and safety

- [ ] A finished session is recorded as finished; one ended early is recorded as unfinished.
- [ ] The least recently finished routine is preselected.
- [ ] The weekly line shows the number of finished sessions and is hidden at zero.
- [ ] A damaged log is reported and kept, and does not stop Limber opening.
- [ ] `limber start <routine>` opens Limber and starts that routine; an unknown name prints the valid names and exits with an error.
- [ ] The safety note appears before the first session and not again once accepted, including when started from the command line.
- [ ] An exercise's warning appears during its gap.
- [ ] `?` shows the shortcuts, safety note and every source.

### M5: Release

- [ ] Every exercise has a published source that matches its movement.
- [ ] All tests pass, and CI is green.
- [ ] The window looks right in a light and a dark theme, with long words and right to left.
- [ ] The owner has used Limber for two weeks without a problem that stops a session.
- [ ] The README has a screenshot, the shortcuts, the safety note and the sources.

## Decisions made after the interview

1. **Chairs:** the NHS page says to use a stable chair without wheels or arms, but most office chairs have both. The safety note therefore includes the chair advice above, and the three Back exercises carry it as their warning.
2. **Wrists has no strengthening move.** No source was found for a seated one without equipment, so this routine is an exception to the agreed mix.
3. **Wrists stretches both sides of the forearm.** The palm-down stretch, fingers up, worked the same side as the palm-up one, so the owner replaced it with the back-of-forearm stretch from the same source.
4. **Back alternates sides** after every repetition, as its sources say. Two of them give no hold, so the side bend and seated march pause for only 1 second.
5. **A fourth routine, Desk reset.** The owner asked for more exercises for computer workers, each checked against several sources. Sources disagree on hold times, so Limber stays inside the range they span. Ankle points carries the chair warning because it lifts a foot. A side press was left out because its sources advise asking a physiotherapist first.
6. **Test seams:** the two above are used as proposed, unless the owner objects.

## Out of Scope for Version 1

- Reminders and the Omarchy bar plugin
- Custom routines
- Voice guidance
- Streaks, goals, charts and pain ratings
- Accounts, analytics and sync
- Languages other than English
- Standing exercises

## Further Notes

- **Why these areas:** a 2025 study of 200 software professionals in India found the lower back (66.7%) and neck (56.9%) were the most affected areas: https://pmc.ncbi.nlm.nih.gov/articles/PMC12349777
- **Sitting:** seated exercises don't replace getting up and moving around. Limber should not suggest that they do.
- **Clinical review:** a volunteer physiotherapist is welcome but does not block release. If one reviews Limber, they are credited with their permission and the wording is updated. Until then, Limber never says it is clinically approved or proven.
- **Evidence:** a Cochrane review found active breaks may have little to no effect on fatigue compared with normal breaks: https://www.cochrane.org/CD012886/OCCHEALTH_work-breaks-preventing-musculoskeletal-symptoms-and-disorders-healthy-workers
- **Translations:** a fluent speaker must check exercise cues and safety wording before a language ships. The scaffold's Danish example catalog is to be removed.
- **Name:** no package named Limber was found in the Arch repositories or the AUR on 2027-01-01. Two projects elsewhere use the name for the same purpose: a break reminder on GitHub (https://github.com/lsharir/limber) and an iPhone stretch timer (https://apps.apple.com/app/id6760346948).
- **CI:** the scaffold's workflow reads its dependencies from Limber's recipe in omarchy-pkgs, which doesn't exist yet. Until it does, CI needs its own dependency list, or it will fail.
- **Licence:** MIT.
