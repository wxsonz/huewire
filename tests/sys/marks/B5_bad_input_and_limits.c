/* B5: file over 1 MiB, bad line format, name >= NAME_MAX_LEN, > MARKS_MAX,
** missing HOME/XDG_STATE_HOME, IO errors. sys/marks/CONTRACT.md */
#include "marks_test.h"

static void	bad(const char *what, const char *data, size_t len)
{
	static t_marks	got;

	mk_put(data, len);
	mk_loads(what, &got, ERR_BAD_INPUT);
}

#define BAD(w, s) bad(w, s, sizeof(s) - 1)

static void	test_bad_files(void)
{
	static t_marks	got;
	static char		big[1048577 + 16];
	char			line[300];
	size_t			off;
	uint32_t		i;

	mk_clear();
	mk_put("fav A", 5);
	mk_loads("no trailing newline", &got, ERR_OK);
	HW_CHECK(got.nfav == 1 && strcmp(got.fav[0], "A") == 0,
		"no trailing newline failed");

	BAD("unknown keyword", "star A\n");
	BAD("uppercase keyword", "Fav A\n");
	BAD("missing space", "favA\n");
	BAD("keyword only", "fav\n");
	BAD("empty name", "fav \n");
	BAD("blank line", "fav A\n\n");
	BAD("NUL in name", "fav A\0B\n");
	BAD("NUL at end", "fav A\n\0");

	/* name of NAME_MAX_LEN bytes */
	snprintf(line, sizeof(line), "fav ");
	memset(line + 4, 'x', NAME_MAX_LEN);
	line[4 + NAME_MAX_LEN] = '\n';
	bad("256-byte name", line, 4 + NAME_MAX_LEN + 1);

	/* 257 favs */
	off = 0;
	for (i = 0; i < MARKS_MAX + 1; i++)
		off += (size_t)snprintf(big + off, sizeof(big) - off, "fav t%u\n", i);
	bad("more than MARKS_MAX fav", big, off);

	/* 257 hidden */
	off = 0;
	for (i = 0; i < MARKS_MAX + 1; i++)
		off += (size_t)snprintf(big + off, sizeof(big) - off,
			"hidden t%u\n", i);
	bad("more than MARKS_MAX hidden", big, off);

	/* 11 recent */
	off = 0;
	for (i = 0; i < MARKS_RECENT + 1; i++)
		off += (size_t)snprintf(big + off, sizeof(big) - off,
			"recent t%u\n", i);
	bad("more than MARKS_RECENT recent", big, off);

	/* over 1 MiB */
	memset(big, 'x', sizeof(big));
	memcpy(big, "fav ", 4);
	big[sizeof(big) - 1] = '\n';
	bad("over 1 MiB", big, 1048577);
}

static void	test_bad_save_and_io(void)
{
	static t_marks	m;
	static t_marks	got;
	char			blocker[1024];
	char			path[1024];
	FILE			*f;

	mk_clear();
	memset(&m, 0, sizeof(m));
	m.nfav = 1;
	memset(m.fav[0], 'a', NAME_MAX_LEN);
	HW_CHECK(marks_save(&m) == ERR_BAD_INPUT, "save 256-byte name");
	m.fav[0][0] = '\0';
	HW_CHECK(marks_save(&m) == ERR_BAD_INPUT, "save empty name");
	snprintf(m.fav[0], NAME_MAX_LEN, "a\nb");
	HW_CHECK(marks_save(&m) == ERR_BAD_INPUT, "save newline in name");

	snprintf(m.fav[0], NAME_MAX_LEN, "A");
	snprintf(blocker, sizeof(blocker), "%s/blocker", g_hw_session);
	unsetenv("XDG_STATE_HOME");
	unsetenv("HOME");
	mk_loads("no home load", &got, ERR_NOT_FOUND);
	HW_CHECK(marks_save(&m) == ERR_NOT_FOUND, "no home save");

	f = fopen(blocker, "w");
	if (f == NULL)
		exit(2);
	fclose(f);
	setenv("XDG_STATE_HOME", blocker, 1);
	HW_CHECK(marks_save(&m) == ERR_IO, "file in way of state dir");

	snprintf(path, sizeof(path), "%s/state", g_hw_session);
	setenv("XDG_STATE_HOME", path, 1);
	if (system("mkdir -p \"$XDG_STATE_HOME/huewire/marks\"") != 0)
		exit(2);
	mk_loads("dir in way of marks file", &got, ERR_IO);
	HW_CHECK(marks_save(&m) == ERR_IO, "dir in way save");
}

int	main(void)
{
	hw_session_begin();
	test_bad_files();
	test_bad_save_and_io();
	return (hw_done());
}
