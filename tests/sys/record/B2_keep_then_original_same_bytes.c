/* B2: keep then original gives the bytes back exactly: empty, NUL bytes,
** CRLF, 1 MiB (the cap: more is ERR_NO_SPACE). sys/record/CONTRACT.md */
#include "record_test.h"

static char	g_big[RECORD_ORIG_MAX + 1];

static void	trip(const char *what, uint32_t i, const char *data, size_t len)
{
	static char	back[RECORD_ORIG_MAX + 16];
	char		msg[256];
	t_text		out;
	t_err		err;

	err = record_keep("app", i, data, len);
	snprintf(msg, sizeof(msg), "%s: record_keep got %s", what, rt_err(err));
	HW_CHECK(err == ERR_OK, msg);
	out = text_init(back, sizeof(back));
	err = record_original("app", i, &out);
	snprintf(msg, sizeof(msg), "%s: record_original got %s", what,
		rt_err(err));
	HW_CHECK(err == ERR_OK, msg);
	snprintf(msg, sizeof(msg), "%s: got %zu bytes, want %zu, or they differ",
		what, out.len, len);
	HW_CHECK(out.len == len && memcmp(back, data, len) == 0, msg);
}

int	main(void)
{
	static char	small[16];
	char		msg[256];
	char		path[1024];
	t_text		out;
	t_err		err;
	size_t		i;

	hw_session_begin();
	trip("empty", 0, "", 0);
	trip("text", 1, "hello\nworld\n", 12);
	trip("NUL bytes", 2, "a\0b\0\0c", 6);
	trip("CRLF", 3, "a\r\nb\r\n\r\n", 8);
	for (i = 0; i < RECORD_ORIG_MAX; i++)
		g_big[i] = (char)(i * 7 + (i >> 8));
	trip("1 MiB", 7, g_big, RECORD_ORIG_MAX);
	/* a second keep of other bytes replaces the first */
	trip("kept again", 1, "x", 1);
	/* over the cap: refused, and nothing changes */
	err = record_keep("app", 1, g_big, RECORD_ORIG_MAX + 1);
	HW_CHECK(err == ERR_NO_SPACE, "1 MiB + 1: keep not ERR_NO_SPACE");
	out = text_init(small, sizeof(small));
	HW_CHECK(record_original("app", 1, &out) == ERR_OK && out.len == 1
		&& small[0] == 'x', "a refused keep changed orig.1");
	/* original: no copy, a buffer too small, an index out of range */
	out = text_init(small, sizeof(small));
	err = record_original("app", 5, &out);
	snprintf(msg, sizeof(msg), "no copy: got %s", rt_err(err));
	HW_CHECK(err == ERR_NOT_FOUND, msg);
	err = record_original("app", 7, &out);
	HW_CHECK(err == ERR_NO_SPACE && out.len == 0 && small[0] == '\0',
		"a small buffer: not ERR_NO_SPACE with out as it was");
	HW_CHECK(record_keep("app", RECORD_ENTRIES_MAX, "a", 1) == ERR_BAD_INPUT,
		"an index past the entries: keep not ERR_BAD_INPUT");
	HW_CHECK(record_original("app", RECORD_ENTRIES_MAX, &out)
		== ERR_BAD_INPUT, "an index past the entries: original not BAD");
	/* the copy is a file beside the manifest */
	rt_path("app", "orig.3", path, sizeof(path));
	HW_CHECK(rt_exists(path), "no orig.3 file in the app's folder");
	return (hw_done());
}
