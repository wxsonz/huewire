/* tests/sys/apply/spicetify_test.h: helpers for the sys/apply spicetify tests
** (sys/apply/CONTRACT.md B1, B6, B9). */
#ifndef SPICETIFY_TEST_H
# define SPICETIFY_TEST_H

# include "apply_test.h"
# include "core/spicetify/spicetify.h"
# include "core/text/text.h"
# include "sys/devtools/devtools.h"

# define AS_PREV_CAP (1u << 20)
# define AS_JS_CAP 4096
# define AS_ACT_CONFIG \
	"spicetify -q -n config current_theme huewire color_scheme huewire"
# define AS_ACT_REFRESH "spicetify -q -n refresh"
# define AS_ACT_BACKUP "spicetify -q -n backup apply"

static inline t_target	at_spicetify(void)
{
	return (at_named("spicetify", TARGET_SPICETIFY));
}

/* $XDG_CONFIG_HOME/spicetify/config-xpui.ini */
static inline void	as_ini_path(char *buf, size_t cap)
{
	snprintf(buf, cap, "%s/spicetify/config-xpui.ini",
		getenv("XDG_CONFIG_HOME"));
}

/* $XDG_CONFIG_HOME/spicetify/Themes/huewire/<name> */
static inline void	as_file_path(char *buf, size_t cap, const char *name)
{
	snprintf(buf, cap, "%s/spicetify/Themes/huewire/%s",
		getenv("XDG_CONFIG_HOME"), name);
}

/* makes $XDG_CONFIG_HOME/spicetify and writes config-xpui.ini (n bytes) */
static inline void	as_put_ini(const char *text, size_t n)
{
	char	dir[PATH_MAX_LEN];
	char	path[PATH_MAX_LEN];
	FILE	*f;

	snprintf(dir, sizeof(dir), "%s/spicetify", getenv("XDG_CONFIG_HOME"));
	mkdir(dir, 0755);
	as_ini_path(path, sizeof(path));
	f = fopen(path, "wb");
	if (f == NULL)
		hw_skip("test setup: could not write config-xpui.ini");
	fwrite(text, 1, n, f);
	fclose(f);
}

/* the test's own spicetify_render of s with pair_side and prev0; NULL
** (and says why) on failure */
static inline char	*as_render(const t_schemes *s, t_side pair_side,
	const char *prev0, t_render *r)
{
	t_target_in	in;
	char		*buf;
	t_err		e;

	buf = malloc(AT_RENDER_CAP);
	if (buf == NULL)
		return (NULL);
	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_CONFIG] = getenv("XDG_CONFIG_HOME");
	in.pair_side = pair_side;
	in.prev[0] = prev0;
	*r = render_init(buf, AT_RENDER_CAP);
	e = spicetify_render(&in, r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "spicetify_render is %d, not ERR_OK\n", (int)e);
		HW_CHECK(0, "the test's own spicetify_render failed (core/spicetify)");
		free(buf);
		return (NULL);
	}
	return (buf);
}

/* the test's own spicetify_live_js of s with pair_side into buf */
static inline void	as_live_js(const t_schemes *s, t_side pair_side,
	char *buf, size_t cap)
{
	t_target_in	in;
	t_text		js;
	t_err		e;

	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_CONFIG] = getenv("XDG_CONFIG_HOME");
	in.pair_side = pair_side;
	js = text_init(buf, cap);
	e = spicetify_live_js(&in, &js);
	HW_CHECK(e == ERR_OK, "the test's own spicetify_live_js failed");
}

/* the 3 record lines a full spicetify run appends with HUEWIRE_RECORD */
static inline void	as_want_record(const t_schemes *s, t_side pair_side,
	const char *act2, char *buf, size_t cap)
{
	char	js[AS_JS_CAP];

	as_live_js(s, pair_side, js, sizeof(js));
	snprintf(buf, cap, "%s\n%s\ndevtools 127.0.0.1:%u xpui %s\n",
		AS_ACT_CONFIG, act2, (unsigned)SPICETIFY_DEVTOOLS_PORT, js);
}

/* 1 when neither color.ini nor user.css exists */
static inline int	as_none_written(void)
{
	char	ini[PATH_MAX_LEN];
	char	css[PATH_MAX_LEN];

	as_file_path(ini, sizeof(ini), "color.ini");
	as_file_path(css, sizeof(css), "user.css");
	return (!at_exists(ini) && !at_exists(css));
}

#endif
