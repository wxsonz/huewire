/* tests/core/vesktop/vesktop_test.h: helpers for core/vesktop's tests:
** schemes from small theme texts and from $HW_THEMES, a rule's variable
** read back. core/vesktop/CONTRACT.md */
#ifndef VESKTOP_TEST_H
# define VESKTOP_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/vesktop/vesktop.h"
# include "../../../core/render/render.h"
# include "../../../core/scheme/scheme.h"
# include "../../../core/text/text.h"
# include "../../../core/theme/theme.h"

# define TT_BUF 262144
# define TT_CONFIG "/hwtest/home/.config"
# define TT_PATH TT_CONFIG "/vesktop/themes/huewire.theme.css"

# define TT_DARK "background = #1e1e2e\nforeground = #cdd6f4\n" \
	"palette = 1=#f38ba8\npalette = 2=#a6e3a1\npalette = 4=#89b4fa\n"
# define TT_LIGHT "background = #eff1f5\nforeground = #4c4f69\n" \
	"palette = 1=#d20f39\npalette = 2=#40a02b\npalette = 4=#1e66f5\n"

static inline void	tt_scheme_text(const char *text, t_scheme *out)
{
	static t_raw	raw;

	if (theme_parse(text, strlen(text), &raw) != ERR_OK
		|| scheme_build(&raw, ACCENT_BLUE, out) != ERR_OK)
	{
		fprintf(stderr, "FAIL: could not build a scheme from test text\n");
		exit(1);
	}
}

static inline void	tt_single(t_schemes *s, const char *text)
{
	memset(s, 0, sizeof(*s));
	s->count = 1;
	s->side[0] = SIDE_SINGLE;
	tt_scheme_text(text, &s->scheme[0]);
}

static inline void	tt_pair(t_schemes *s)
{
	memset(s, 0, sizeof(*s));
	s->count = 2;
	s->side[0] = SIDE_LIGHT;
	s->side[1] = SIDE_DARK;
	tt_scheme_text(TT_LIGHT, &s->scheme[0]);
	tt_scheme_text(TT_DARK, &s->scheme[1]);
}

static inline t_target_in	tt_in(const t_schemes *s, const char *config)
{
	t_target_in	in;

	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_CONFIG] = config;
	return (in);
}

/* "#rrggbb" of c */
static inline void	tt_hex(t_rgb c, char out[8])
{
	snprintf(out, 8, "#%02x%02x%02x", c.r, c.g, c.b);
}

/* 1 when the text from `from` holds "  --<name>: <hex> !important;\n"
** before the next "}" */
static inline int	tt_var_is(const char *from, const char *name, t_rgb c)
{
	char		want[256];
	char		hex[8];
	const char	*end;
	const char	*at;

	tt_hex(c, hex);
	snprintf(want, sizeof(want), "  --%s: %s !important;\n", name, hex);
	end = strchr(from, '}');
	at = strstr(from, want);
	return (at != NULL && (end == NULL || at < end));
}

/* the rule that starts with sel + " {" in data, or NULL */
static inline const char	*tt_rule(const char *data, const char *sel)
{
	char		want[256];
	const char	*at;

	snprintf(want, sizeof(want), "%s {\n", sel);
	at = strstr(data, want);
	return (at);
}

#endif
