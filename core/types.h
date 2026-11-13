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

#endif
