/* core/claude/claude.c: one Claude Code theme per account, as gcs's claude
** target writes it. core/claude/CONTRACT.md */
#include "claude.h"
#include "../colour/colour.h"
#include "../render/render.h"
#include "../text/text.h"
#include <string.h>

# define CLAUDE_TAIL "/themes/huewire.json"

/* the scheme role each accent colour is, in accent order */
static const t_role	ACCENT_ROLE[ACCENT_COUNT] = {
	ROLE_RED, ROLE_GREEN, ROLE_YELLOW, ROLE_BLUE, ROLE_MAGENTA, ROLE_CYAN
};

/* each accent colour's name in Claude Code's spelling (ansi:<name>) */
static const char	*const ACCENT_NAME[ACCENT_COUNT] = {
	"red", "green", "yellow", "blue", "magenta", "cyan"
};

static const t_rgb	INK_BLACK = {0, 0, 0};
static const t_rgb	INK_WHITE = {255, 255, 255};

/* the length of dir, at most PATH_MAX_LEN */
static size_t	dir_len(const char *dir)
{
	size_t	n;

	n = 0;
	while (n < PATH_MAX_LEN && dir[n] != '\0')
		n++;
	return (n);
}

/* the account's theme file, dir + CLAUDE_TAIL with its NUL, fits */
static bool	path_fits(const char *dir)
{
	return (dir_len(dir) + sizeof(CLAUDE_TAIL) <= PATH_MAX_LEN);
}

/* dir + CLAUDE_TAIL into path; only after path_fits(dir) */
static void	account_path(const char *dir, char *path)
{
	size_t	n;

	n = dir_len(dir);
	memcpy(path, dir, n);
	memcpy(path + n, CLAUDE_TAIL, sizeof(CLAUDE_TAIL));
}

/* the input is whole: a NULL-free config, a theme or a pair, and every
** account's theme file fits */
static bool	input_ok(const t_target_in *in)
{
	/* 1. the pointers, and a count that is a theme or a pair */
	if (in->schemes == NULL || in->cfg == NULL)
		return (false);
	if (in->schemes->count != 1 && in->schemes->count != 2)
		return (false);
	/* 2. every account's path */
	uint32_t	k;

	for (k = 0; k < in->cfg->naccounts; k++)
	{
		if (!path_fits(in->cfg->account[k].dir))
			return (false);
	}
	return (true);
}

/* the scheme the files are built from: the one theme, or a pair's side
** (a pair is LIGHT then DARK; claude_side is LIGHT, else DARK) */
static const t_scheme	*pick(const t_schemes *s, t_side side)
{
	if (s->count == 1)
		return (&s->scheme[0]);
	if (side == SIDE_LIGHT)
		return (&s->scheme[0]);
	return (&s->scheme[1]);
}

static bool	rgb_same(t_rgb a, t_rgb b)
{
	return (a.r == b.r && a.g == b.g && a.b == b.b);
}

/* the scheme's colour for an accent (gcs's s[name]) */
static t_rgb	accent_pick(const t_scheme *s, t_accent colour)
{
	return (s->role[ACCENT_ROLE[colour]]);
}

/* gcs's slot(): the terminal slot's name when the pick is one (ANSI 1 to 6
** are the accents, 9 to 14 their bright twins), else the hex */
static void	put_clawd_body(t_text *t, const t_scheme *s, t_accent colour)
{
	t_rgb		pick;
	uint32_t	ansi_index;

	pick = accent_pick(s, colour);
	ansi_index = 1 + (uint32_t)colour;
	text_put(t, "\"");
	if (rgb_same(pick, s->ansi[ansi_index]))
		text_putf(t, "ansi:%s", ACCENT_NAME[colour]);
	else if (rgb_same(pick, s->ansi[ansi_index + 8]))
		text_putf(t, "ansi:%sBright", ACCENT_NAME[colour]);
	else
		text_put_hex(t, pick);
	text_put(t, "\"");
}

/* gcs's max(black, white, key=contrast): white only when it reads better */
static void	put_clawd_background(t_text *t, t_rgb bg)
{
	bool	white;

	white = colour_contrast(INK_WHITE, bg) > colour_contrast(INK_BLACK, bg);
	if (white)
		text_put(t, "\"#ffffff\"");
	else
		text_put(t, "\"#000000\"");
}

/* the file's text: gcs's json.dumps(theme, indent=2) and a newline */
static void	put_theme(t_text *t, const t_scheme *s, t_accent colour)
{
	text_put(t, "{\n");
	text_put(t, "  \"name\": "
		"\"huewire (`huewire set` rewrites this file)\",\n");
	text_put(t, "  \"base\": ");
	if (s->is_dark)
		text_put(t, "\"dark\",\n");
	else
		text_put(t, "\"light\",\n");
	text_put(t, "  \"overrides\": {\n");
	text_put(t, "    \"clawd_body\": ");
	put_clawd_body(t, s, colour);
	text_put(t, ",\n");
	text_put(t, "    \"clawd_background\": ");
	put_clawd_background(t, accent_pick(s, colour));
	text_put(t, "\n");
	text_put(t, "  }\n");
	text_put(t, "}\n");
}

t_err	claude_render(const t_target_in *in, t_render *out)
{
	const t_scheme	*scheme;

	/* 1. bad input leaves out as it is */
	if (!input_ok(in))
		return (ERR_BAD_INPUT);
	/* 2. the scheme every file is built from */
	scheme = pick(in->schemes, in->cfg->claude_side);
	/* 3. one file per account that exists, in config order */
	uint32_t	k;
	char		path[PATH_MAX_LEN];

	for (k = 0; k < in->cfg->naccounts; k++)
	{
		if (!in->cfg->account[k].exists)
			continue ;
		account_path(in->cfg->account[k].dir, path);
		render_file_begin(out, path);
		put_theme(&out->text, scheme, in->cfg->account[k].colour);
		render_file_end(out);
	}
	/* 4. ERR_NO_SPACE when anything didn't fit */
	return (out->err);
}
