/* B5: dirs: save then load gives ndir and every dir back (none, one,
** RECORD_DIRS_MAX); more, or a dir after a file: ERR_BAD_INPUT.
** sys/record/CONTRACT.md */
#include "record_test.h"

#define BAD(w, s) bad(w, s, sizeof(s) - 1)
#define HEAD "file /a\nexisted yes\norig yes\n"

static void	bad(const char *what, const char *data, size_t len)
{
	t_record	got;

	rt_put("d", data, len);
	rt_loads(what, "d", &got, ERR_BAD_INPUT);
	HW_CHECK(got.ndir == 0, "bad manifest left ndir non-zero");
}

static void	good_dirs(void)
{
	t_record	r;
	char		buf[16384];
	char		msg[256];
	long		n;
	uint32_t	i;

	/* 1. none */
	memset(&r, 0, sizeof(r));
	r.entry[0] = rt_entry("/a", false, "");
	r.count = 1;
	HW_CHECK(record_save("d0", &r) == ERR_OK, "none: save failed");
	rt_same("none", "d0", &r);

	/* 2. one dir before file, with spaces, UTF-8 and #; check exact text */
	memset(&r, 0, sizeof(r));
	snprintf(r.dir[0], PATH_MAX_LEN, "/h/My Dir/#nvim 日本語");
	r.ndir = 1;
	r.entry[0] = rt_entry("/h/My Dir/#nvim 日本語/init.lua", false, "");
	r.count = 1;
	HW_CHECK(record_save("d1", &r) == ERR_OK, "one dir: save failed");
	n = rt_read("d1", buf, sizeof(buf));
	HW_CHECK(n > 0 && strcmp(buf,
		"dir /h/My Dir/#nvim 日本語\n"
		"file /h/My Dir/#nvim 日本語/init.lua\n"
		"existed no\norig no\n") == 0,
		"dir manifest text mismatch");
	rt_same("one dir", "d1", &r);

	/* 3. RECORD_DIRS_MAX dirs with RECORD_ENTRIES_MAX entries */
	memset(&r, 0, sizeof(r));
	for (i = 0; i < RECORD_DIRS_MAX; i++)
		snprintf(r.dir[i], PATH_MAX_LEN, "/tmp/d/%u", i);
	r.ndir = RECORD_DIRS_MAX;
	for (i = 0; i < RECORD_ENTRIES_MAX; i++)
	{
		snprintf(msg, sizeof(msg), "/tmp/f/%u", i);
		r.entry[i] = rt_entry(msg, false, "");
	}
	r.count = RECORD_ENTRIES_MAX;
	HW_CHECK(record_save("dmax", &r) == ERR_OK, "max dirs: save failed");
	rt_same("max dirs", "dmax", &r);

	/* 4. dirs only (no file entries) */
	memset(&r, 0, sizeof(r));
	snprintf(r.dir[0], PATH_MAX_LEN, "/tmp/only/a");
	snprintf(r.dir[1], PATH_MAX_LEN, "/tmp/only");
	r.ndir = 2;
	HW_CHECK(record_save("donly", &r) == ERR_OK, "dirs only: save failed");
	rt_same("dirs only", "donly", &r);
}

static void	bad_dirs(void)
{
	t_record	r;
	char		line[PATH_MAX_LEN + 64];
	char		many[512];
	int			i;

	/* 1. dir after file (at any stage), bare dir, empty dir, too long */
	BAD("dir right after file", "file /a\ndir /d\nexisted yes\norig yes\n");
	BAD("dir after entry", HEAD "dir /d\n");
	BAD("dir after value", HEAD "value k v\ndir /d\n");
	BAD("bare dir", "dir\n" HEAD);
	BAD("empty dir", "dir \n" HEAD);

	memset(line, 'd', sizeof(line));
	memcpy(line, "dir ", 4);
	line[4 + PATH_MAX_LEN] = '\n';
	bad("dir of PATH_MAX_LEN bytes", line, 4 + PATH_MAX_LEN + 1);

	/* 2. more than RECORD_DIRS_MAX dirs */
	memset(many, 0, sizeof(many));
	for (i = 0; i <= RECORD_DIRS_MAX; i++)
		snprintf(many + strlen(many), 32, "dir /d/%d\n", i);
	bad("too many dirs", many, strlen(many));

	/* 3. bad saves */
	memset(&r, 0, sizeof(r));
	r.ndir = RECORD_DIRS_MAX + 1;
	HW_CHECK(record_save("sdir", &r) == ERR_BAD_INPUT, "9 dirs saved");
	r.ndir = 1;
	HW_CHECK(record_save("sdir", &r) == ERR_BAD_INPUT, "empty dir saved");
	snprintf(r.dir[0], PATH_MAX_LEN, "/a\nb");
	HW_CHECK(record_save("sdir", &r) == ERR_BAD_INPUT, "dir with \\n saved");
	memset(r.dir[0], 'd', PATH_MAX_LEN);
	HW_CHECK(record_save("sdir", &r) == ERR_BAD_INPUT, "unterminated dir");
}

int	main(void)
{
	hw_session_begin();
	good_dirs();
	bad_dirs();
	return (hw_done());
}
