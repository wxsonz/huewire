/* B4: an app name with /, empty or ..; a manifest not in the format, a line
** too long, too many entries or values: ERR_BAD_INPUT, out count 0. A save
** that would not read back is refused too. sys/record/CONTRACT.md */
#include "record_test.h"

#define BAD(w, s) bad(w, s, sizeof(s) - 1)
#define D64 "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
#define HEAD "file /a\nexisted yes\norig yes\n"

static void	bad(const char *what, const char *data, size_t len)
{
	t_record	got;

	rt_put("m", data, len);
	rt_loads(what, "m", &got, ERR_BAD_INPUT);
}

static void	names(void)
{
	t_record	r;
	t_text		out;
	char		buf[8];
	char		long_name[300];
	const char	*bad_name[] = {"", "a/b", "/", "..", ".", "../x"};
	size_t		i;

	memset(&r, 0, sizeof(r));
	out = text_init(buf, sizeof(buf));
	memset(long_name, 'n', sizeof(long_name) - 1);
	long_name[sizeof(long_name) - 1] = '\0';
	for (i = 0; i < sizeof(bad_name) / sizeof(bad_name[0]); i++)
	{
		rt_loads(bad_name[i], bad_name[i], &r, ERR_BAD_INPUT);
		HW_CHECK(record_save(bad_name[i], &r) == ERR_BAD_INPUT,
			"a bad name: save not ERR_BAD_INPUT");
		HW_CHECK(record_keep(bad_name[i], 0, "a", 1) == ERR_BAD_INPUT,
			"a bad name: keep not ERR_BAD_INPUT");
		HW_CHECK(record_original(bad_name[i], 0, &out) == ERR_BAD_INPUT,
			"a bad name: original not ERR_BAD_INPUT");
		HW_CHECK(record_drop(bad_name[i]) == ERR_BAD_INPUT,
			"a bad name: drop not ERR_BAD_INPUT");
	}
	rt_loads("a 299 byte name", long_name, &r, ERR_BAD_INPUT);
}

static void	formats(void)
{
	static char	big[110000];
	char		line[PATH_MAX_LEN + 64];
	t_record	got;

	BAD("unknown word", "colour red\n");
	BAD("a line before any file", "existed yes\n");
	BAD("a blank line", HEAD "\n");
	BAD("a leading blank line", "\n" HEAD);
	BAD("a NUL", "file /a\0b\nexisted yes\norig yes\n");
	BAD("file with an empty path", "file \nexisted yes\norig yes\n");
	BAD("fileX", "fileX\nexisted yes\norig yes\n");
	BAD("existed missing", "file /a\norig yes\n");
	BAD("orig missing", "file /a\nexisted yes\n");
	BAD("only a file line", "file /a\n");
	BAD("orig before existed", "file /a\norig yes\nexisted yes\n");
	BAD("existed twice", "file /a\nexisted yes\nexisted no\norig yes\n");
	BAD("existed maybe", "file /a\nexisted maybe\norig yes\n");
	BAD("existed bare", "file /a\nexisted\norig yes\n");
	BAD("orig Yes", "file /a\nexisted yes\norig Yes\n");
	BAD("wrote bare", HEAD "wrote\n");
	BAD("wrote twice", HEAD "wrote " D64 "\nwrote " D64 "\n");
	BAD("wrote past 64", HEAD "wrote " D64 "0\n");
	BAD("wrote after a value", HEAD "value k v\nwrote " D64 "\n");
	BAD("value with no key", HEAD "value \n");
	BAD("value with an empty key", HEAD "value  v\n");
	BAD("value alone", HEAD "value\n");
	BAD("value before orig", "file /a\nexisted yes\nvalue k v\norig yes\n");
	BAD("a file's line before its file", "wrote " D64 "\n");
	BAD("an indented line", " file /a\nexisted yes\norig yes\n");
	BAD("a second entry cut short", HEAD "file /b\nexisted no\n");
	BAD("too many values", HEAD "value a 1\nvalue b 2\nvalue c 3\n"
		"value d 4\nvalue e 5\n");
	/* a path and a value one byte too long, a key too long */
	memset(line, 'p', sizeof(line));
	memcpy(line, "file ", 5);
	memcpy(line + PATH_MAX_LEN + 5, "\nexisted yes\norig yes\n", 22);
	bad("a path of PATH_MAX_LEN bytes", line, PATH_MAX_LEN + 5 + 22);
	snprintf(line, sizeof(line), HEAD "value %032d x\n", 0);
	bad("a key of RECORD_KEY_LEN bytes", line, strlen(line));
	memset(line, 'v', sizeof(line));
	memcpy(line, HEAD "value k ", 36);
	line[36 + RECORD_VALUE_LEN] = '\n';
	bad("a value of RECORD_VALUE_LEN bytes", line, 36 + RECORD_VALUE_LEN + 1);
	/* too many entries; and a file over the cap */
	memset(big, 0, sizeof(big));
	for (int e = 0; e <= RECORD_ENTRIES_MAX; e++)
		snprintf(big + strlen(big), 100, "file /%d\nexisted no\norig no\n",
			e);
	bad("too many entries", big, strlen(big));
	memset(big, 'x', sizeof(big));
	bad("a file over the cap", big, sizeof(big));
	/* the same text with the last entry the right size is fine */
	rt_put("m", HEAD, sizeof(HEAD) - 1);
	rt_loads("a good manifest", "m", &got, ERR_OK);
	HW_CHECK(got.count == 1, "a good manifest: count is not 1");
}

static void	saves(void)
{
	t_record	r;
	char		buf[64];
	char		path[1024];

	memset(&r, 0, sizeof(r));
	r.count = RECORD_ENTRIES_MAX + 1;
	HW_CHECK(record_save("s", &r) == ERR_BAD_INPUT, "9 entries saved");
	r.count = 1;
	r.entry[0] = rt_entry("/a\nb", true, "");
	HW_CHECK(record_save("s", &r) == ERR_BAD_INPUT, "a path with \\n saved");
	r.entry[0] = rt_entry("/a", true, "");
	r.entry[0].nvalue = RECORD_VALUES_MAX + 1;
	HW_CHECK(record_save("s", &r) == ERR_BAD_INPUT, "5 values saved");
	r.entry[0].nvalue = 0;
	rt_value(&r.entry[0], "a b", "x");
	HW_CHECK(record_save("s", &r) == ERR_BAD_INPUT, "a key with a space");
	r.entry[0].nvalue = 0;
	rt_value(&r.entry[0], "", "x");
	HW_CHECK(record_save("s", &r) == ERR_BAD_INPUT, "an empty key saved");
	r.entry[0].nvalue = 0;
	rt_value(&r.entry[0], "k", "x\ny");
	HW_CHECK(record_save("s", &r) == ERR_BAD_INPUT, "a value with \\n saved");
	memset(r.entry[0].path, 'p', sizeof(r.entry[0].path));
	r.entry[0].nvalue = 0;
	HW_CHECK(record_save("s", &r) == ERR_BAD_INPUT, "a path with no end");
	rt_path("s", "manifest", path, sizeof(path));
	HW_CHECK(!rt_exists(path) && rt_read("s", buf, sizeof(buf)) < 0,
		"a refused save wrote a manifest");
}

int	main(void)
{
	hw_session_begin();
	names();
	formats();
	saves();
	return (hw_done());
}
