/* core/types.h: the types more than one folder uses (LAYOUT-4).
** Only the manager changes this file. project/PROJECT.md, "The top". */
#ifndef TYPES_H
# define TYPES_H

# include <stdbool.h>
# include <stddef.h>
# include <stdint.h>

/* every error any published function returns */
typedef enum e_err
{
	ERR_OK,
	ERR_NOT_BUILT,
	ERR_BAD_INPUT,
	ERR_NOT_FOUND,
	ERR_NO_SPACE,
	ERR_IO,
	ERR_COUNT
}	t_err;

/* one sRGB colour, 8 bits a channel: gcs's "#rrggbb" string, exactly */
typedef struct s_rgb
{
	uint8_t	r;
	uint8_t	g;
	uint8_t	b;
}	t_rgb;

# define NAME_MAX_LEN 256
# define PATH_MAX_LEN 4096
# define ANSI_COUNT 16

/* the six colours of a theme besides its palette, in Ghostty's names */
typedef enum e_slot
{
	SLOT_BG,
	SLOT_FG,
	SLOT_CURSOR,
	SLOT_CURSOR_TEXT,
	SLOT_SEL_BG,
	SLOT_SEL_FG,
	SLOT_COUNT
}	t_slot;

/* a theme as its file gives it: what is set, and to what (gcs's "raw") */
typedef struct s_raw
{
	char	name[NAME_MAX_LEN];
	char	source[PATH_MAX_LEN];
	t_rgb	ansi[ANSI_COUNT];
	bool	has_ansi[ANSI_COUNT];
	t_rgb	slot[SLOT_COUNT];
	bool	has_slot[SLOT_COUNT];
}	t_raw;

/* the colour that marks the active thing; gcs's config "accent" */
typedef enum e_accent
{
	ACCENT_RED,
	ACCENT_GREEN,
	ACCENT_YELLOW,
	ACCENT_BLUE,
	ACCENT_MAGENTA,
	ACCENT_CYAN,
	ACCENT_COUNT
}	t_accent;

/* every derived role; the order is gcs's scheme.build, not the JSON's */
typedef enum e_role
{
	ROLE_BG,
	ROLE_FG,
	ROLE_CURSOR,
	ROLE_CURSOR_TEXT,
	ROLE_SEL_BG,
	ROLE_SEL_FG,
	ROLE_SURFACE0,
	ROLE_SURFACE1,
	ROLE_SURFACE2,
	ROLE_OVERLAY,
	ROLE_SUBTLE,
	ROLE_MUTED,
	ROLE_RED,
	ROLE_GREEN,
	ROLE_YELLOW,
	ROLE_BLUE,
	ROLE_MAGENTA,
	ROLE_CYAN,
	ROLE_ORANGE,
	ROLE_ACCENT,
	ROLE_ON_ACCENT,
	ROLE_RED_BG,
	ROLE_GREEN_BG,
	ROLE_YELLOW_BG,
	ROLE_BLUE_BG,
	ROLE_CYAN_BG,
	ROLE_COUNT
}	t_role;

/* one theme's full role table (gcs's scheme dict) */
typedef struct s_scheme
{
	char	theme_name[NAME_MAX_LEN];
	char	source[PATH_MAX_LEN];
	bool	is_dark;
	t_rgb	ansi[ANSI_COUNT];
	t_rgb	role[ROLE_COUNT];
}	t_scheme;

/* which side a scheme is for: gcs's keys "single", "light", "dark" */
typedef enum e_side
{
	SIDE_SINGLE,
	SIDE_LIGHT,
	SIDE_DARK,
	SIDE_COUNT
}	t_side;

/* one theme (count 1, SIDE_SINGLE) or a pair (count 2, LIGHT then DARK) */
typedef struct s_schemes
{
	uint32_t	count;
	t_side		side[2];
	t_scheme	scheme[2];
}	t_schemes;

/* text built into memory the caller owns; core/text writes it.
** data is always NUL-terminated; full is set once anything didn't fit,
** and then the text is incomplete. */
typedef struct s_text
{
	char	*data;
	size_t	cap;
	size_t	len;
	bool	full;
}	t_text;

/* where a target's files live; sys/paths resolves each to a directory */
typedef enum e_base
{
	BASE_HOME,
	BASE_CONFIG,
	BASE_DATA,
	BASE_STATE,
	BASE_CACHE,
	BASE_COUNT
}	t_base;

# define ACCOUNTS_MAX 8

# define HERMES_SKINS_MAX 8
# define HERMES_KEEP_MAX 32
# define HERMES_KEY_LEN 64

/* one Hermes skin to recolour (gcs hermes.skins): its Hermes home, the
** skin's name (<home>/skins/<skin>.yaml) and the keys it keeps as the
** skin has them */
typedef struct s_hermes_skin
{
	char		home[PATH_MAX_LEN];
	char		skin[NAME_MAX_LEN];
	uint32_t	nkeep;
	char		keep[HERMES_KEEP_MAX][HERMES_KEY_LEN];
}	t_hermes_skin;

/* one Claude Code account (gcs's claude_accounts): its config folder, the
** palette colour its mascot wears, and whether the folder is there */
typedef struct s_account
{
	char		dir[PATH_MAX_LEN];
	t_accent	colour;
	bool		exists;
}	t_account;

/* config's `targets`: at most TARGETS_MAX names, as written (sys/recolour
** checks them against the targets), each shorter than TARGET_NAME_LEN */
# define TARGETS_MAX 16
# define TARGET_NAME_LEN 16

/* the user's settings ($XDG_CONFIG_HOME/huewire/config.toml), gcs's keys;
** core/config parses them, sys/config resolves the folders */
typedef struct s_config
{
	t_accent	accent;
	t_side		kde_side;
	t_side		claude_side;
	bool			nvim_tier1;
	bool			kde_panel_shadow;
	bool			kde_wallpaper;
	uint32_t		ntargets;
	char			target[TARGETS_MAX][TARGET_NAME_LEN];
	uint32_t		naccounts;
	t_account		account[ACCOUNTS_MAX];
	uint32_t		nskins;
	t_hermes_skin	skin[HERMES_SKINS_MAX];
	char			hermes_light_theme[NAME_MAX_LEN];
	char			hermes_dark_theme[NAME_MAX_LEN];
}	t_config;

# define KDE_PANELS 4

/* Plasma now, for kde (sys/de_kde reads it, sys/apply fills it): the
** active colour scheme and Plasma style ("" when unset), the slot to
** render (KDE_SLOT_A or B, core/kde), and Breeze's panel SVGs already
** stripped of their shadows (NULL, 0: not installed), one per
** kde_panel_dir(i); only read when kde_panel_shadow is false */
typedef struct s_kde_in
{
	char		scheme[NAME_MAX_LEN];
	char		style[NAME_MAX_LEN];
	uint32_t	slot;
	const char	*panel[KDE_PANELS];
	size_t		panel_len[KDE_PANELS];
}	t_kde_in;

/* what the user chose (sys/state keeps it): one theme (count 1, name[0])
** or a pair (count 2, name[0] the light theme, name[1] the dark one);
** count 0 is nothing chosen yet */
typedef struct s_choice
{
	uint32_t	count;
	char		name[2][NAME_MAX_LEN];
}	t_choice;

/* what every target renders from (core/<target>/CONTRACT.md).
** pair_side: for an app with no light/dark of its own, the side of a pair
** it uses (gcs's kde_side): SIDE_LIGHT, else SIDE_DARK (so 0 means dark).
** prev[i]: for hermes, the text of cfg->skin[i]'s file now (NULL: no
** file); for spicetify, prev[0] is spicetify's config-xpui.ini (NULL: no
** file). companion: the other side's scheme from hermes_<side>_theme
** (NULL: derive it); only hermes reads it. kde: Plasma now (NULL for
** every other target). sys/apply fills them. */
typedef struct s_target_in
{
	const t_schemes	*schemes;
	const char		*dir[BASE_COUNT];
	t_side			pair_side;
	const t_config	*cfg;
	const char		*prev[HERMES_SKINS_MAX];
	const t_scheme	*companion;
	const t_kde_in	*kde;
}	t_target_in;

# define RENDER_FILES_MAX 32
# define RENDER_ACTIONS_MAX 16
# define ACTION_ARGS_MAX 16

/* one rendered file: offsets into t_render.text; the path is absolute
** and NUL-terminated, the data is len bytes (it may hold NULs) */
typedef struct s_rfile
{
	size_t	path;
	size_t	data;
	size_t	len;
}	t_rfile;

/* one process to run after the files changed (a reload): argc offsets
** into t_render.text, each a NUL-terminated argument */
typedef struct s_action
{
	uint32_t	argc;
	size_t		arg[ACTION_ARGS_MAX];
}	t_action;

/* what a target renders: its files, then its reloads, in one buffer the
** caller owns (core/render builds it). err is ERR_NO_SPACE once anything
** didn't fit. must_act: run the actions even when no file changed (kde:
** the slot to show isn't the one shown); render_init clears it. */
typedef struct s_render
{
	t_text		text;
	uint32_t	nfiles;
	t_rfile		file[RENDER_FILES_MAX];
	uint32_t	nactions;
	t_action	action[RENDER_ACTIONS_MAX];
	bool		open;
	bool		must_act;
	t_err		err;
}	t_render;

/* every app huewire recolours; sys/apply names them (g-03 to g-10, vesktop,
** sway) */
typedef enum e_target
{
	TARGET_TMUX,
	TARGET_GHOSTTY,
	TARGET_MAKO,
	TARGET_FUZZEL,
	TARGET_YAZI,
	TARGET_CLAUDE,
	TARGET_NVIM,
	TARGET_HERMES,
	TARGET_SPICETIFY,
	TARGET_KDE,
	TARGET_VESKTOP,
	TARGET_SWAY,
	TARGET_COUNT
}	t_target;

#endif
