/* tests/sys/apply/kde_test.h: helpers for the sys/apply kde tests
** (sys/apply/CONTRACT.md B1-B6, B10). */
#ifndef KDE_TEST_H
# define KDE_TEST_H

# include "apply_test.h"
# include "core/kde/kde.h"
# include "core/panelsvg/panelsvg.h"
# include "core/text/text.h"
# include "sys/de_kde/de_kde.h"
# include "sys/exec/exec.h"
# include <errno.h>
# include <zlib.h>

# define AK_PANELS_CAP (1u << 20)
# define AK_JS_CAP 4096

static inline t_target	at_kde(void)
{
	return (at_named("kde", TARGET_KDE));
}

static inline void	ak_mkdir_p(const char *path)
{
	char	tmp[PATH_MAX_LEN];
	size_t	i;
	size_t	len;

	len = strlen(path);
	if (len >= sizeof(tmp))
		hw_skip("test setup: path too long");
	memcpy(tmp, path, len + 1);
	for (i = 1; i <= len; i++)
	{
		if (tmp[i] == '/' || tmp[i] == '\0')
		{
			char	saved;

			saved = tmp[i];
			tmp[i] = '\0';
			if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
				hw_skip("test setup: mkdir failed");
			tmp[i] = saved;
		}
	}
}

static inline void	ak_write_bytes(const char *path, const void *data,
	size_t len, mode_t mode)
{
	FILE	*f;

	f = fopen(path, "wb");
	if (f == NULL || (len > 0 && fwrite(data, 1, len, f) != len)
		|| fclose(f) != 0)
		hw_skip("test setup: could not write file");
	chmod(path, mode);
}

static inline void	ak_put_state(const char *scheme, const char *style)
{
	char	path[PATH_MAX_LEN];
	char	body[512];

	snprintf(path, sizeof(path), "%s/kdeglobals", getenv("XDG_CONFIG_HOME"));
	if (scheme != NULL)
	{
		snprintf(body, sizeof(body), "[General]\nColorScheme=%s\n", scheme);
		ak_write_bytes(path, body, strlen(body), 0644);
	}
	else
		unlink(path);
	snprintf(path, sizeof(path), "%s/plasmarc", getenv("XDG_CONFIG_HOME"));
	if (style != NULL)
	{
		snprintf(body, sizeof(body), "[Theme]\nname=%s\n", style);
		ak_write_bytes(path, body, strlen(body), 0644);
	}
	else
		unlink(path);
}

static inline size_t	ak_gzip(const char *raw, size_t raw_len, char *out,
	size_t cap)
{
	z_stream	zs;
	int			r;

	memset(&zs, 0, sizeof(zs));
	r = deflateInit2(&zs, 6, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY);
	if (r != Z_OK)
		return (0);
	zs.next_in = (Bytef *)(uintptr_t)raw;
	zs.avail_in = (uInt)raw_len;
	zs.next_out = (Bytef *)out;
	zs.avail_out = (uInt)cap;
	r = deflate(&zs, Z_FINISH);
	deflateEnd(&zs);
	return (r == Z_STREAM_END ? (size_t)zs.total_out : 0);
}

static inline void	ak_make_tool(const char *dir, const char *name,
	const char *body)
{
	char	path[PATH_MAX_LEN];
	char	all[4096];

	snprintf(path, sizeof(path), "%s/%s", dir, name);
	snprintf(all, sizeof(all), "#!/bin/sh\n%s\n", body);
	ak_write_bytes(path, all, strlen(all), 0755);
}

/* the test's own kde_render of s with cfg, kde and pair_side; NULL on fail */
static inline char	*ak_render(const t_schemes *s, const t_config *cfg,
	const t_kde_in *kde, t_render *r)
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
	in.dir[BASE_DATA] = getenv("XDG_DATA_HOME");
	in.dir[BASE_STATE] = getenv("XDG_STATE_HOME");
	in.dir[BASE_CACHE] = getenv("XDG_CACHE_HOME");
	in.pair_side = SIDE_DARK;
	if (cfg != NULL && cfg->kde_side == SIDE_LIGHT)
		in.pair_side = SIDE_LIGHT;
	in.cfg = cfg;
	in.kde = kde;
	*r = render_init(buf, AT_RENDER_CAP);
	e = kde_render(&in, r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "kde_render is %d, not ERR_OK\n", (int)e);
		HW_CHECK(0, "the test's own kde_render failed (core/kde)");
		free(buf);
		return (NULL);
	}
	return (buf);
}

/* "wrote <path>\n" for all rendered files, then "ran <action>\n" for all */
static inline void	ak_want_out(const t_render *r, bool wrote, char *buf,
	size_t cap)
{
	uint32_t	i;
	uint32_t	k;
	size_t		n;

	buf[0] = '\0';
	if (wrote)
	{
		for (i = 0; i < r->nfiles; i++)
		{
			n = strlen(buf);
			snprintf(buf + n, cap - n, "wrote %s\n", render_path(r, i));
		}
	}
	for (i = 0; i < r->nactions; i++)
	{
		n = strlen(buf);
		snprintf(buf + n, cap - n, "ran ");
		for (k = 0; k < r->action[i].argc; k++)
		{
			if (k > 0)
				strncat(buf, " ", cap - strlen(buf) - 1);
			at_quote(buf, cap, render_arg(r, i, k));
		}
		strncat(buf, "\n", cap - strlen(buf) - 1);
	}
}

/* expected qdbus6 line for kde_wallpaper_js */
static inline void	ak_qdbus_line(const t_schemes *s, t_side side,
	char *buf, size_t cap)
{
	t_target_in	in;
	char		js_buf[AK_JS_CAP];
	t_text		js;
	t_text		out;
	const char	*argv[6];

	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.pair_side = side;
	js = text_init(js_buf, sizeof(js_buf));
	HW_CHECK(kde_wallpaper_js(&in, &js) == ERR_OK, "kde_wallpaper_js failed");
	argv[0] = "qdbus6";
	argv[1] = "org.kde.plasmashell";
	argv[2] = "/PlasmaShell";
	argv[3] = "org.kde.PlasmaShell.evaluateScript";
	argv[4] = js_buf;
	argv[5] = NULL;
	out = text_init(buf, cap);
	HW_CHECK(exec_line(argv, &out) == ERR_OK, "exec_line failed");
	text_put(&out, "\n");
}

#endif
