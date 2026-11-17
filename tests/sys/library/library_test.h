/* tests/sys/library/library_test.h: shared by the sys/library tests (not a
** test). Theme folders in the session, theme files made for the tests,
** a t_text built by hand with a prefix (library_find appends), and error
** names so a stub fails with "not built". */
#ifndef LIBRARY_TEST_H
# define LIBRARY_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/text/text.h"
# include "../../../sys/library/library.h"
# include <errno.h>

# define LT_PREFIX "pre:"
# define LT_PATH 1024

/* the four kinds of theme folder (B1), in search order */
enum e_lt_dir
{
	LT_CONFIG,
	LT_DATA,
	LT_DIRS1,
	LT_DIRS2,
	LT_DIR_COUNT
};

static char	g_lt_dir[LT_DIR_COUNT][LT_PATH];

static inline const char	*lt_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

/* mkdir -p */
static inline void	lt_mkdirs(const char *path)
{
	char	buf[LT_PATH];
	size_t	i;

	snprintf(buf, sizeof(buf), "%s", path);
	for (i = 1; buf[i] != '\0'; i++)
	{
		if (buf[i] != '/')
			continue ;
		buf[i] = '\0';
		mkdir(buf, 0755);
		buf[i] = '/';
	}
	mkdir(buf, 0755);
}

/* a file at path (parents made) holding content */
static inline void	lt_write(const char *path, const char *content)
{
	char	dir[LT_PATH];
	char	*slash;
	FILE	*f;

	snprintf(dir, sizeof(dir), "%s", path);
	slash = strrchr(dir, '/');
	if (slash != NULL)
	{
		*slash = '\0';
		lt_mkdirs(dir);
	}
	f = fopen(path, "w");
	if (f == NULL || fputs(content, f) < 0 || fclose(f) != 0)
	{
		fprintf(stderr, "test setup: cannot write %s: %s\n", path,
			strerror(errno));
		exit(2);
	}
}

/* a small theme whose background is #0000<bg> and palette 3 #010203 */
static inline void	lt_theme(const char *path, unsigned bg)
{
	char	content[256];

	snprintf(content, sizeof(content),
		"# made for the sys/library tests\n"
		"background = #0000%02x\n"
		"foreground = #eeeeee\n"
		"palette = 3=#010203\n", bg & 0xffu);
	lt_write(path, content);
}

/* path = the folder kind's theme folder, "/", name */
static inline void	lt_in(char *path, size_t cap, int kind, const char *name)
{
	if (snprintf(path, cap, "%s/%s", g_lt_dir[kind], name) >= (int)cap)
	{
		fprintf(stderr, "test setup: path too long\n");
		exit(2);
	}
}

/* a session (hwtest.h) whose XDG_DATA_DIRS is two folders inside it, so
** nothing on the machine can match; the theme folders are not made */
static inline void	lt_session(void)
{
	char	dirs[2 * LT_PATH + 2];

	hw_session_begin();
	snprintf(g_lt_dir[LT_CONFIG], LT_PATH, "%s/ghostty/themes",
		getenv("XDG_CONFIG_HOME"));
	snprintf(g_lt_dir[LT_DATA], LT_PATH, "%s/huewire/themes",
		getenv("XDG_DATA_HOME"));
	snprintf(g_lt_dir[LT_DIRS1], LT_PATH, "%s/dirs1/ghostty/themes",
		g_hw_session);
	snprintf(g_lt_dir[LT_DIRS2], LT_PATH, "%s/dirs2/ghostty/themes",
		g_hw_session);
	snprintf(dirs, sizeof(dirs), "%s/dirs1:%s/dirs2", g_hw_session,
		g_hw_session);
	setenv("XDG_DATA_DIRS", dirs, 1);
}

/* a text in buf holding LT_PREFIX; bytes after it are 'X' */
static inline t_text	lt_text(char *buf, size_t cap)
{
	t_text	t;

	memset(buf, 'X', cap);
	memcpy(buf, LT_PREFIX, sizeof(LT_PREFIX));
	t.data = buf;
	t.cap = cap;
	t.len = sizeof(LT_PREFIX) - 1;
	t.full = false;
	return (t);
}

/* library_find(name) gives ERR_OK and appends want */
static inline void	lt_finds(const char *what, const char *name,
	const char *want)
{
	char	buf[PATH_MAX_LEN + 64];
	char	full[PATH_MAX_LEN + 64];
	char	msg[3 * PATH_MAX_LEN];
	t_text	t;
	t_err	err;

	t = lt_text(buf, sizeof(buf));
	err = library_find(name, &t);
	snprintf(full, sizeof(full), "%s%s", LT_PREFIX, want);
	if (err != ERR_OK)
	{
		snprintf(msg, sizeof(msg), "%s: library_find(\"%s\") got %s, "
			"want ERR_OK", what, name, lt_err(err));
		HW_CHECK(0, msg);
		return ;
	}
	snprintf(msg, sizeof(msg), "%s: library_find(\"%s\") gave \"%.*s\", "
		"want \"%s\"", what, name, (int)t.len, t.data, full);
	HW_CHECK(t.len == strlen(full) && strcmp(t.data, full) == 0
		&& !t.full, msg);
}

/* library_find(name) gives want_err */
static inline void	lt_find_fails(const char *what, const char *name,
	t_err want_err)
{
	char	buf[PATH_MAX_LEN + 64];
	char	msg[PATH_MAX_LEN + 256];
	t_text	t;
	t_err	err;

	t = lt_text(buf, sizeof(buf));
	err = library_find(name, &t);
	snprintf(msg, sizeof(msg), "%s: library_find(\"%s\") got %s, want %s",
		what, name, lt_err(err), lt_err(want_err));
	HW_CHECK(err == want_err, msg);
}

/* library_load(name) gives ERR_OK, name, source want, background #0000<bg>
** and palette 3 #010203 (lt_theme) */
static inline void	lt_loads(const char *what, const char *name,
	const char *want, unsigned bg)
{
	static t_raw	out;
	char			msg[3 * PATH_MAX_LEN];
	t_err			err;

	memset(&out, 0, sizeof(out));
	err = library_load(name, &out);
	if (err != ERR_OK)
	{
		snprintf(msg, sizeof(msg), "%s: library_load(\"%s\") got %s, "
			"want ERR_OK", what, name, lt_err(err));
		HW_CHECK(0, msg);
		return ;
	}
	snprintf(msg, sizeof(msg), "%s: library_load(\"%s\") name \"%.256s\"",
		what, name, out.name);
	HW_CHECK(strcmp(out.name, name) == 0, msg);
	snprintf(msg, sizeof(msg), "%s: library_load(\"%s\") source \"%.*s\", "
		"want \"%s\"", what, name, PATH_MAX_LEN, out.source, want);
	HW_CHECK(strcmp(out.source, want) == 0, msg);
	snprintf(msg, sizeof(msg), "%s: library_load(\"%s\") background is not "
		"#0000%02x (the wrong file was read?)", what, name, bg);
	HW_CHECK(out.has_slot[SLOT_BG] && out.slot[SLOT_BG].r == 0
		&& out.slot[SLOT_BG].g == 0 && out.slot[SLOT_BG].b == bg, msg);
	snprintf(msg, sizeof(msg), "%s: library_load(\"%s\") palette 3 is not "
		"#010203", what, name);
	HW_CHECK(out.has_ansi[3] && out.ansi[3].r == 1 && out.ansi[3].g == 2
		&& out.ansi[3].b == 3, msg);
}

/* library_load(name) gives want_err and leaves out unchanged (B4) */
static inline void	lt_load_fails(const char *what, const char *name,
	t_err want_err)
{
	static t_raw	out;
	static t_raw	before;
	char			msg[PATH_MAX_LEN + 256];
	t_err			err;

	memset(&out, 0x5a, sizeof(out));
	memcpy(&before, &out, sizeof(out));
	err = library_load(name, &out);
	snprintf(msg, sizeof(msg), "%s: library_load(\"%s\") got %s, want %s",
		what, name, lt_err(err), lt_err(want_err));
	HW_CHECK(err == want_err, msg);
	snprintf(msg, sizeof(msg), "%s: library_load(\"%s\") changed out on "
		"error", what, name);
	HW_CHECK(memcmp(&out, &before, sizeof(out)) == 0, msg);
}

/* library_list appends to a text holding LT_PREFIX: ERR_OK, and then the
** names in want (comma separated, "" for none), each with its NUL, and
** count names */
static inline void	lt_lists(const char *what, const char *want)
{
	static char	buf[1 << 18];
	static char	expect[1 << 18];
	char		msg[512];
	t_text		t;
	uint32_t	n;
	uint32_t	want_n;
	size_t		len;
	size_t		i;
	t_err		err;

	len = sizeof(LT_PREFIX) - 1;
	memcpy(expect, LT_PREFIX, len);
	want_n = 0;
	for (i = 0; want[i] != '\0'; i++)
	{
		if (i == 0 || want[i - 1] == ',')
			want_n++;
		expect[len++] = (want[i] == ',') ? '\0' : want[i];
	}
	if (want_n > 0)
		expect[len++] = '\0';
	t = lt_text(buf, sizeof(buf));
	n = 0xdeadu;
	err = library_list(&t, &n);
	snprintf(msg, sizeof(msg), "%s: library_list got %s, want ERR_OK", what,
		lt_err(err));
	HW_CHECK(err == ERR_OK, msg);
	snprintf(msg, sizeof(msg), "%s: count %u, want %u", what, n, want_n);
	HW_CHECK(n == want_n, msg);
	snprintf(msg, sizeof(msg), "%s: names differ from \"%.100s\" (len "
		"%zu, want %zu)", what, want, t.len, len);
	HW_CHECK(t.len == len && memcmp(t.data, expect, len) == 0 && !t.full,
		msg);
}

/* the file kinds of a folder: a regular file with the name */
static inline void	lt_file(int kind, const char *name)
{
	char	path[LT_PATH];

	lt_in(path, sizeof(path), kind, name);
	lt_theme(path, 0x10);
}

#endif
