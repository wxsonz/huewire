# LATER.md: ideas kept for later

Good ideas that aren't needed yet. Each says where it comes from, and when
it would be worth doing.

- **The manager fresh for every goal.** The Ralph loop and OpenClaw's
  heartbeat start every pass with an empty context, so a long loop never
  fills up. Here the manager keeps its pane, because you talk to it there.
  Worth doing if its context fills up on long runs, as it did in the Taiko
  run: each `next` letter for a new goal starts a new manager session,
  when you haven't typed in its pane for a while. The journal and
  `project/GOALS.md` already make that safe.
- **Claude Code hooks.** A Stop hook says exactly when a Claude agent's
  turn ends; today the postman guesses from the screen (TEAM-18), which
  works for every harness. A hook after each edit could run quick checks.
  Sources: the Claude Code hooks docs; HumanLayer ("never send an LLM to
  do a linter's job").
- **A second kind.** When a second project of one kind comes along (a web
  app, a CLI tool), lift what its decisions and contracts share into
  `kinds/<kind>.md` (R-005).
- **Clean up the store.** Every template commit a project used stays
  unpacked in `~/.local/share/sclaude/` (R-012). Each is about 1 MB. Worth
  a `sclaude clean` that keeps only the snapshots some project's
  `.sclaude` points at, once the folder grows big.
- **Cost per goal.** The journal could note what each goal cost (time,
  cards, QA rounds), so the manager and you learn which goals are cheap and which
  aren't.
- **Agents on other machines.** Grok Bot and Muse give each agent its own
  cloud machine. Here everything runs in your tmux. Worth looking at if
  the team needs to run while your machine is off.
- **More of the team maker.** The first part is built (R-007): bosses,
  role files, saved designs, the designer. Left for later:
  - a role's own mail rights (which subjects it may send, to whom), if a
    custom role starts sending work sideways
  - a design that also carries the TEAM_ settings (idle, quiet, clear)
  - a "describe it" mode: tell the manager the team you want in words,
    and it drafts the design for your OK
- **A sandbox per agent.** Card agents run unattended, and the worktree
  and the scope check cover only what changes in that worktree (`USING.md`,
  "What unattended covers"). A container or a bubblewrap jail per card,
  with only its worktree and its mailbox writable and the network off
  unless the card needs it, would cover the rest. Worth doing before the
  team works on anything with secrets, or on a machine you share.
