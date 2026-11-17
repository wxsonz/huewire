/* tests/core/panelsvg/panelsvg_test.h: helpers for core/panelsvg tests:
** running gcs_ref.py strip-shadow, packing XML into gzip, comparing bytes.
** core/panelsvg/CONTRACT.md */
#ifndef PANELSVG_TEST_H
# define PANELSVG_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/panelsvg/panelsvg.h"
# include "../../../core/text/text.h"
# include <sys/wait.h>
# include <zlib.h>

static char	g_pt_python[PATH_MAX_LEN];
static char	g_pt_ref[PATH_MAX_LEN];
static char	g_pt_work_buf[PANELSVG_WORK_MIN];
static char	g_pt_out_buf[PANELSVG_IN_MAX];
static char	g_pt_want_buf[PANELSVG_IN_MAX];
static char	g_pt_in_buf[PANELSVG_IN_MAX];

/* resolve HW_GCS before hw_session_begin() changes HOME */
static inline void	pt_setup_env(void)
{
	const char	*v;
	const char	*home;
	char		gcs[PATH_MAX_LEN];

	v = getenv("PYTHON3");
	snprintf(g_pt_python, sizeof(g_pt_python), "%s",
		v && *v ? v : "python3");
	v = getenv("HW_TESTLIB");
	snprintf(g_pt_ref, sizeof(g_pt_ref), "%s/gcs_ref.py",
		v && *v ? v : "tests/lib");
	home = getenv("HOME");
	v = getenv("HW_GCS");
	if (v == NULL || *v == '\0')
		v = "~/_dot/ghostty_colour_sync";
	if (v[0] == '~' && v[1] == '/' && home != NULL)
		snprintf(gcs, sizeof(gcs), "%s/%s", home, v + 2);
	else
		snprintf(gcs, sizeof(gcs), "%s", v);
	setenv("HW_GCS", gcs, 1);
}

/* run "$PYTHON3 -I gcs_ref.py strip-shadow <path>" into g_pt_want_buf */
static inline int	pt_gcs_strip(const char *path, size_t *want_len)
{
	char	cmd[4 * PATH_MAX_LEN];
	FILE	*p;
	int		st;

	*want_len = 0;
	snprintf(cmd, sizeof(cmd), "'%s' -I '%s' strip-shadow '%s'",
		g_pt_python, g_pt_ref, path);
	p = popen(cmd, "r");
	if (p == NULL)
		return (-1);
	*want_len = fread(g_pt_want_buf, 1, sizeof(g_pt_want_buf), p);
	st = pclose(p);
	return (WIFEXITED(st) ? WEXITSTATUS(st) : -1);
}

/* pack raw bytes into gzip in g_pt_in_buf; returns compressed length */
static inline size_t	pt_gzip(const char *raw, size_t raw_len)
{
	z_stream	zs;
	int			r;

	memset(&zs, 0, sizeof(zs));
	r = deflateInit2(&zs, 6, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY);
	if (r != Z_OK)
		return (0);
	zs.next_in = (Bytef *)(uintptr_t)raw;
	zs.avail_in = (uInt)raw_len;
	zs.next_out = (Bytef *)g_pt_in_buf;
	zs.avail_out = (uInt)sizeof(g_pt_in_buf);
	r = deflate(&zs, Z_FINISH);
	deflateEnd(&zs);
	return (r == Z_STREAM_END ? (size_t)zs.total_out : 0);
}

/* compare got[0..got_len] with want[0..want_len], printing first mismatch */
static inline int	pt_same_bytes(const char *label, const char *got,
			size_t got_len, const char *want, size_t want_len)
{
	size_t	i;

	for (i = 0; i < got_len && i < want_len && got[i] == want[i]; i++)
		;
	if (i == got_len && i == want_len)
		return (1);
	fprintf(stderr, "%s: differs at byte %zu (got_len=%zu, want_len=%zu)\n",
		label, i, got_len, want_len);
	return (0);
}

#endif
