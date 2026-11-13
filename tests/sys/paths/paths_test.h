/* tests/sys/paths/paths_test.h: shared by the sys/paths tests (not a test).
** Builds a t_text by hand (core/types.h) holding a prefix, so each check
** also sees that paths_* appends; names errors so a stub fails with
** "not built". */
#ifndef PATHS_TEST_H
# define PATHS_TEST_H

# include "../../lib/hwtest.h"
# include "../../../sys/paths/paths.h"

# define PT_PREFIX "pre:"

static const char	*g_pt_kind[] = {"XDG_CONFIG", "XDG_DATA", "XDG_STATE",
	"XDG_CACHE", "XDG_RUNTIME"};

static inline const char	*pt_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

/* a text in buf holding PT_PREFIX; bytes after it are 'X' */
static inline t_text	pt_text(char *buf, size_t cap)
{
	t_text	t;

	memset(buf, 'X', cap);
	memcpy(buf, PT_PREFIX, sizeof(PT_PREFIX));
	t.data = buf;
	t.cap = cap;
	t.len = sizeof(PT_PREFIX) - 1;
	t.full = false;
	return (t);
}

static inline void	pt_env(const char *var, const char *value)
{
	if (value == NULL)
		unsetenv(var);
	else
		setenv(var, value, 1);
}

/* checks that err is ERR_OK and t holds PT_PREFIX then want */
static inline void	pt_holds(const char *what, t_err err, const t_text *t,
	const char *want)
{
	char	full[PATH_MAX_LEN + 16];
	char	msg[3 * PATH_MAX_LEN + 1024];
	size_t	n;

	snprintf(full, sizeof(full), "%s%s", PT_PREFIX, want);
	n = strlen(full);
	if (err != ERR_OK)
	{
		snprintf(msg, sizeof(msg), "%s: got %s, want ERR_OK [%s]",
			what, pt_err(err), want);
		HW_CHECK(0, msg);
		return ;
	}
	snprintf(msg, sizeof(msg), "%s: got len %zu [%.*s], want len %zu [%s]",
		what, t->len, (int)(t->len < t->cap ? t->len : t->cap), t->data,
		n, full);
	HW_CHECK(t->len == n && !t->full && memcmp(t->data, full, n + 1) == 0,
		msg);
}

/* paths_dir(kind) into a roomy text: ERR_OK and want */
static inline void	pt_dir_is(const char *what, t_xdg kind, const char *want)
{
	char	buf[PATH_MAX_LEN];
	char	label[512];
	t_text	t;

	t = pt_text(buf, sizeof(buf));
	snprintf(label, sizeof(label), "%s: %s", g_pt_kind[kind], what);
	pt_holds(label, paths_dir(kind, &t), &t, want);
}

/* paths_data_dirs() into a roomy text: ERR_OK and want */
static inline void	pt_dirs_is(const char *what, const char *want)
{
	char	buf[PATH_MAX_LEN];
	t_text	t;

	t = pt_text(buf, sizeof(buf));
	pt_holds(what, paths_data_dirs(&t), &t, want);
}

/* checks err == want_err and that t is exactly as pt_text left it */
static inline void	pt_unchanged(const char *what, t_err err, t_err want_err,
	const t_text *t, const char *buf, size_t cap)
{
	char	msg[512];
	size_t	i;
	int		same;

	snprintf(msg, sizeof(msg), "%s: got %s, want %s", what, pt_err(err),
		pt_err(want_err));
	HW_CHECK(err == want_err, msg);
	same = (t->data == buf && t->cap == cap && !t->full
			&& t->len == sizeof(PT_PREFIX) - 1
			&& memcmp(buf, PT_PREFIX, sizeof(PT_PREFIX)) == 0);
	for (i = sizeof(PT_PREFIX); same && i < cap; i++)
		same = (buf[i] == 'X');
	snprintf(msg, sizeof(msg), "%s: out changed (len %zu, full %d, [%.*s])",
		what, t->len, (int)t->full, (int)(t->len < cap ? t->len : cap),
		t->data);
	HW_CHECK(same, msg);
}

#endif
