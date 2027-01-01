# Backlog

Tasks are in the order they should be done. Each task gets its GitHub issue number when it starts.

## M1 — Figure test

### T1 · #1 · feat/figure-test · Priority: High · Depends on: none

**What:** Draw the chin tuck and palm-up wrist stretch in code, as an animation and as still pictures.

**Acceptance Criteria:**
- [x] Both exercises animate from start to hold and back.
- [x] Both can be shown as still start and hold pictures with an arrow.
- [x] The figure's colours change with the theme.
- [x] The highlighted area is visible in both exercises.
- [x] UI: the figure is readable in a light and a dark theme (checked by eye).
- [x] UI: the owner approves the look. If not, Limber uses still pictures.

**Subtasks:**
- [x] S1: Figure item that blends a start and a hold pose — depends on: none
- [x] S2: Chin tuck, seen from the side — depends on: S1
- [x] S3: Palm-up wrist stretch, close up — depends on: S1
- [x] S4: Preview window with animation and still modes — depends on: S2, S3
- [x] S5: Lint script, and CI with its own dependency list — depends on: none

---

## M2 — Session flow, with Neck and shoulders

### T2 · feat/neck-routine · Priority: High · Depends on: T1

**What:** Describe exercises and routines as data, with the full Neck and shoulders routine.

**Acceptance Criteria:**
- [x] Every exercise has a name, type, timing, cue, common mistake, highlighted area and source.
- [x] Neck and shoulders lasts between 2:30 and 3:30, gaps included.

**Subtasks:**
- [x] S1: Exercise and routine data — depends on: none
- [x] S2: Read each source in full and settle final timings — depends on: S1

### T3 · feat/neck-routine · Priority: High · Depends on: T1

**What:** Draw the side neck stretch, shoulder rolls and shoulder-blade squeeze.

**Acceptance Criteria:**
- [x] Each exercise animates from start to hold and back, and has still pictures.
- [x] Exercises with two sides are drawn for both sides.
- [x] UI: each is readable in a light and a dark theme (checked by eye).

**Subtasks:**
- [x] S1: Front view of the seated figure — depends on: none
- [x] S2: The three exercises — depends on: S1

### T4 · feat/session · Priority: High · Depends on: T2

**What:** Turn a routine into timed steps, using a clock that tests can control.

**Acceptance Criteria:**
- [x] A routine runs to the end without input.
- [x] A 5-second gap comes before each exercise.
- [x] Pausing and resuming loses no time.
- [x] Previous and next move between exercises.
- [x] Exercises with two sides count each side separately.
- [x] Repeated exercises report the current repetition.

**Subtasks:**
- [x] S1: Build the steps from a routine — depends on: none
- [x] S2: Run, pause, skip and go back — depends on: S1

### T5 · feat/session · Priority: High · Depends on: T3, T4

**What:** Build the home and session screens.

**Acceptance Criteria:**
- [x] Home lists three routines with their length; those not built are shown as unavailable.
- [x] Space starts the selected routine, then pauses and resumes it.
- [x] The gap shows the next pose and its cue.
- [x] Left and Right change exercise, and Escape returns home.

**Subtasks:**
- [x] S1: Home screen — depends on: none
- [x] S2: Session screen — depends on: S1

### T6 · feat/tones · Priority: Medium · Depends on: T5

**What:** Play soft hold and release tones, with a remembered mute.

**Acceptance Criteria:**
- [x] Hold and release play different tones.
- [x] M mutes and unmutes.
- [x] The mute choice survives a restart.

**Subtasks:**
- [x] S1: Make the two tones — depends on: none
- [x] S2: Play them without slowing the window's opening — depends on: S1

---

## M3 — Wrists, Back and Desk reset

### T7 · #11 · feat/wrists-routine · Priority: High · Depends on: T5

**What:** Add the Wrists routine.

**Acceptance Criteria:**
- [x] All three exercises have both poses, a cue, a common mistake and a source.
- [x] The routine lasts between 2:30 and 3:30.
- [x] 2 selects it.

**Subtasks:**
- [x] S1: Back-of-forearm and palms-together figures — depends on: none
- [x] S2: Routine data — depends on: S1

### T8 · #13 · feat/back-routine · Priority: High · Depends on: T5

**What:** Add the seated Back routine.

**Acceptance Criteria:**
- [x] All three exercises have both poses, a cue, a common mistake and a source.
- [x] All three carry the chair warning.
- [x] The routine lasts between 2:30 and 3:30.
- [x] 3 selects it.

**Subtasks:**
- [x] S1: Twist, side bend and seated march figures — depends on: none
- [x] S2: Routine data — depends on: S1

### T14 · #15 · feat/desk-routine · Priority: High · Depends on: T8

**What:** Add the Desk reset routine for people who work at a computer.

**Acceptance Criteria:**
- [x] All five exercises have both poses, a cue, a common mistake and a source, and the PRD lists a second source for each.
- [x] Both sides of the neck turn, arm across chest and ankle points are drawn.
- [x] Ankle points carries the chair warning.
- [x] The routine lasts between 2:30 and 3:30.
- [x] 4 selects it.

**Subtasks:**
- [x] S1: Five figures — depends on: none
- [x] S2: Routine data — depends on: S1

---

## M4 — Log, command and safety

### T9 · #17 · feat/session-log · Priority: High · Depends on: T5

**What:** Record sessions, preselect a routine and show the weekly line.

**Acceptance Criteria:**
- [x] A session that reaches the end is recorded as finished; one ended early, including by quitting, as unfinished.
- [x] The least recently finished routine is preselected.
- [x] The weekly line counts finished sessions and is hidden at zero.
- [x] A damaged log is reported and kept, and Limber still opens.

**Subtasks:**
- [x] S1: Read and write the log atomically — depends on: none
- [x] S2: Preselection and weekly line — depends on: S1

### T10 · #19 · feat/safety-and-help · Priority: High · Depends on: T5

**What:** Add the safety note, exercise warnings and help overlay.

**Acceptance Criteria:**
- [x] The safety note appears before the first session and not again once accepted.
- [x] An exercise's warning appears during its gap. (Done in T8.)
- [x] `?` shows the shortcuts, safety note and every source.

**Subtasks:**
- [x] S1: Safety note — depends on: none
- [x] S2: Warnings and help — depends on: S1

### T11 · #21 · feat/start-command · Priority: Medium · Depends on: T10

**What:** Add `limber start <routine>`.

**Acceptance Criteria:**
- [x] It opens Limber and starts that routine.
- [x] An unknown name prints the valid names and exits with an error.
- [x] The safety note still appears first if it has not been accepted.

**Subtasks:**
- [x] S1: Command line — depends on: none

---

## M5 — Release

### T12 · #23 · chore/release-checks · Priority: High · Depends on: T7, T8, T9, T10, T11, T14

**What:** Finish the README and the last checks, then start two weeks of use.

**Acceptance Criteria:**
- [x] Every exercise's source matches its movement.
- [x] The README has a screenshot, the shortcuts, the safety note and the sources.
- [x] UI: long words and right-to-left layout look right (checked by eye).
- [ ] The owner has used Limber for two weeks without a problem that stops a session.

**Subtasks:**
- [x] S1: README and icon — depends on: none
- [x] S2: Layout checks — depends on: S1

### T13 · chore/package · Priority: Medium · Depends on: T12

**What:** Tag a release and submit the omarchy-pkgs recipe.

**Acceptance Criteria:**
- [ ] The package builds from the release and installs Limber in the launcher.

**Subtasks:**
- [ ] S1: Release and recipe — depends on: none
