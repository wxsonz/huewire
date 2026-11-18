# GOALS.md: the team's goals, in order (rules/06_loop.md)

> Yours: you write the goals and put them in order, top first. When the
> team is free, the postman gives the manager the first `todo` one
> (LOOP-15). The manager sets it `doing`, then `done` or `blocked`, and
> may add a goal of its own as `proposed`. Only you make a goal `todo`
> (LOOP-13). The shape of a goal: `rules/templates/GOAL.md`.
>
> Status: `proposed` (an idea, waiting for you) → `todo` (yours to say) →
> `doing` → `done`, or `blocked` (it waits on you: the reason is under it).

## g-01 the top
Status: done
WHY         START-1, START-2: every later goal copies this shape
DONE WHEN   make check passes (stubs, a smoke test, the gcs reference
            harness runs and writes its outputs outside git)
            PROJECT.md filled in; a CONTRACT.md and stub per folder
            the human approved the layout (START-2)
LIMITS      no logic inside folders; no new dependency beyond the distro
BRING BACK  the layout itself (always the human's, START-2)

## g-02 core: colour, themes, roles, `huewire dump`
Status: done
WHY         priority 1: every target is built on the roles
DONE WHEN   make check passes
            `huewire dump <theme> --json` equals gcs's scheme for all 819
            themes (a ctest over the reference harness)
            a misspelled accent is an error, not blue (gcs bug 3)
LIMITS      core/ and cli/ dump only; no sys/ beyond reading a theme file
BRING BACK  any place where matching gcs and fixing it disagree

## g-03 target: tmux
Status: done
WHY         priority 1; the simplest target, sets the pattern for the rest
DONE WHEN   byte-for-byte gcs for all 819 themes; reload goes through the
            recorded exec (DESK-8)
LIMITS      one core target folder; the shared target interface may grow
BRING BACK  nothing expected

## g-04 target: ghostty
Status: done
WHY         priority 1; new (gcs read Ghostty, huewire writes it)
DONE WHEN   the include file holds the 22 colours; reload via D-Bus
            `reload-config` is recorded, never sent, in tests
LIMITS      never touches the real Ghostty config (that is g-13)
BRING BACK  the include file's format if it can't be Ghostty's own

## g-05 targets: mako, fuzzel
Status: done
WHY         priority 1; small templates
DONE WHEN   byte-for-byte gcs for all 819 themes, each
LIMITS      one folder each
BRING BACK  nothing expected

## g-06 targets: yazi, claude
Status: done
WHY         priority 1
DONE WHEN   byte-for-byte gcs for all 819 themes; one Claude theme per
            account with its mascot colour, as gcs
LIMITS      one folder each
BRING BACK  nothing expected

## g-07 target: nvim
Status: done
WHY         priority 1; the measured mapping and the official ports
DONE WHEN   byte-for-byte gcs for all 819 themes; mapping.json,
            overrides.json, tier1.json become C data at build time;
            the digest covers the mapping too (gcs bug 2)
LIMITS      research/ stays Python and outside our build's run time
BRING BACK  nothing expected

## g-08 target: hermes
Status: done (its check passed 2026-11-17: docs/project/g-08-check.md)
WHY         priority 1
DONE WHEN   byte-for-byte gcs for all 819 themes, `keep` keys per agent
LIMITS      one folder
BRING BACK  whether `hermes_dark_theme` keeps gcs's behaviour

## g-09 target: kde
Status: done (2026-11-18: B10 X,Y,X and retry tests, every theme x accent)
WHY         priority 1; the slow tier and gcs's worst bug
DONE WHEN   byte-for-byte gcs for all 819 themes; X, Y, X ends on X
            (gcs bug 1, a test with Plasma recorded); a failed apply is
            retried
LIMITS      sys/de_kde/ for the Plasma calls; core renders only
BRING BACK  nothing expected

## g-10 target: spicetify
Status: done (2026-11-18: render, live JS, file patch, all recorded)
WHY         priority 1
DONE WHEN   byte-for-byte gcs for all 819 themes; the DevTools live CSS
            and the file patch both recorded in tests
LIMITS      one folder; no Spotify restart (gcs never did one)
BRING BACK  nothing expected

## g-11 state and the command
Status: done (2026-11-18: cli B1-B11 tested; a live preview step 1.76 ms median)
WHY         priority 1, 2: `set`, `preview`, `revert`, `current`, `next`,
            `prev`, `list --json`, light/dark pairs, the three tiers
DONE WHEN   cli/CONTRACT.md's shapes and exit codes all tested;
            a preview step for the tier-1 targets under 30 ms (measured)
LIMITS      writes only inside test sessions
BRING BACK  the list order and grouping (BRIEF open questions 1-3:
            answered 2026-11-17, BRIEF "What the human decided").
            Favourites, recent and hide come with g-14 (the window).

## g-12 install and uninstall
Status: done (check: docs/project/g-12-check.md)
WHY         DESK-7: one include line per app, idempotent, reversible
DONE WHEN   install twice = once; uninstall restores the config bytes
LIMITS      tested on copies only
BRING BACK  nothing expected

## g-13 the cutover from gcs
Status: done 2026-11-18 (the human approved; steps: docs/project/g-13-cutover.md)
WHY         done looks like: huewire runs the human's desktop
DONE WHEN   the human ran it and approved
LIMITS      every step on the real desktop is the human's to approve
BRING BACK  all of it (MISSION: You decide)

## g-14 the window
Status: done 2026-11-18, the human approved (a layer-shell drawer from the right edge, else a
            plain window; the human chose it)
            First the window (033-036); then favourites, recent and hide,
            each a command first (DESK-4).
WHY         priority 3: scroll through themes, the desktop repaints live
DONE WHEN   qmllint and offscreen window tests pass; the human scrolls
            through themes live; layer-shell and plain window both work
LIMITS      gui/ and sys/session/ only; no feature that isn't a command (DESK-4)
BRING BACK  where the window lives and how it looks (open question 5)

## g-15 a second desktop
Status: proposed
WHY         priority 4: GNOME/GTK/portal parts
DONE WHEN   runs on GNOME or a wlroots desktop (in a VM or nested session)
LIMITS      sys/de_<desktop>/ folders only
BRING BACK  which desktop first

## g-16 immersion
Status: doing (2026-11-18; design: docs/project/g-16-immersion.md)
WHY         the human: changing themes should feel like one smooth event
DONE WHEN   the window comes in and goes out row by row from the centre;
            a move floods the panel with the new theme while every app
            repaints at once; Spotify follows each move; the human approves
LIMITS      gui/qml/, sys/apply/ (live Spotify), sys/recolour/ (all at once)
BRING BACK  how it feels; whether KDE should follow each move too
