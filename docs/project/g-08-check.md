# g-08 hermes: its check

> From the v1 manager's handover, 2026-11-17. Sent to qa-1, never reported.
> Run these on main, change nothing, and record pass/fail with the last lines.

DONE WHEN  1. make build && ctest --test-dir build -R '^core/hermes/'
              (byte-for-byte gcs for all 819 themes x 6 accents, pairs, kept keys)
           2. ctest --test-dir build -R '^(core/config|sys/config|sys/apply)/'
              (hermes keys, [[hermes_skins]], skin resolution, apply B8)
           3. end to end, in a throwaway session (HOME, XDG_CONFIG_HOME,
              XDG_CACHE_HOME, XDG_STATE_HOME, XDG_DATA_HOME, XDG_RUNTIME_DIR under
              a mktemp -d folder T; XDG_DATA_DIRS left as it is; HUEWIRE_RECORD
              set; HW_GCS=$HOME/_dot/ghostty_colour_sync saved first): write
              $XDG_CONFIG_HOME/huewire/config.toml with hermes_home = "T/home/.hermes",
              hermes_skin = "a", hermes_keep = ["ui_accent"]; a prior
              T/home/.hermes/skins/a.yaml with `name: a`, a `banner_title: x` line
              and a `colors:` block holding `  ui_accent: "#123456"`;
              copy it aside; build/cli/huewire apply --target hermes "Kanso Ink";
              then restore the copy and run HW_GCS_CONFIG=<that config.toml>
              python3 -I tests/lib/gcs_ref.py render hermes blue T/home T/ref "Kanso Ink";
              the two skins are equal once gcs's tag line and block comment are
              replaced by huewire's (core/hermes/CONTRACT.md), and ui_accent stays
              "#123456" in dark_colors
           4. make check
