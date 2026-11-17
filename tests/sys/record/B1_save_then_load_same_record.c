/* B1: save then load gives the record back: paths and values with spaces,
** UTF-8 and #; an entry with no file; RECORD_ENTRIES_MAX entries; the
** manifest's text is the contract's. sys/record/CONTRACT.md */
#include "record_test.h"

#define DIGEST "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"

int	main(void)
{
	t_record	r;
	char		buf[8192];
	char		msg[256];
	long		n;
	t_err		err;
	uint32_t	i;

	hw_session_begin();
	/* 1. no record yet */
	rt_loads("no record", "tmux", &r, ERR_OK);
	HW_CHECK(r.count == 0, "no record: count is not 0");
	/* 2. the manifest's text, byte for byte */
	memset(&r, 0, sizeof(r));
	r.entry[0] = rt_entry("/home/u/.tmux.conf", true, DIGEST);
	r.entry[1] = rt_entry("", false, "");
	rt_value(&r.entry[1], "flags", "--a  --b");
	rt_value(&r.entry[1], "empty", "");
	rt_value(&r.entry[1], "none", NULL);
	r.count = 2;
	err = record_save("tmux", &r);
	snprintf(msg, sizeof(msg), "record_save got %s", rt_err(err));
	HW_CHECK(err == ERR_OK, msg);
	n = rt_read("tmux", buf, sizeof(buf));
	HW_CHECK(n > 0 && strcmp(buf, "file /home/u/.tmux.conf\nexisted yes\n"
		"orig yes\nwrote " DIGEST "\nfile\nexisted no\norig no\n"
		"value flags --a  --b\nvalue empty \nvalue none\n") == 0,
		"the manifest's text is not the contract's");
	rt_same("two entries", "tmux", &r);
	/* 3. spaces, UTF-8 and # in paths and values */
	memset(&r, 0, sizeof(r));
	r.entry[0] = rt_entry("/h/My Dir/#conf 日本語 🌙.toml", true, "");
	rt_value(&r.entry[0], "k", "  # a  Ünï 日本語  ");
	r.entry[0].has_orig = false;
	r.count = 1;
	HW_CHECK(record_save("my app", &r) == ERR_OK, "unusual text: save failed");
	rt_same("unusual text", "my app", &r);
	/* 4. the most entries, each with the most values */
	memset(&r, 0, sizeof(r));
	for (i = 0; i < RECORD_ENTRIES_MAX; i++)
	{
		snprintf(msg, sizeof(msg), "/f/%u", i);
		r.entry[i] = rt_entry(msg, i % 2 == 0, DIGEST);
		rt_value(&r.entry[i], "a", "1");
		rt_value(&r.entry[i], "b", NULL);
		rt_value(&r.entry[i], "c", "x y");
		rt_value(&r.entry[i], "d", "");
	}
	r.count = RECORD_ENTRIES_MAX;
	HW_CHECK(record_save("full", &r) == ERR_OK, "a full record: save failed");
	rt_same("a full record", "full", &r);
	/* 5. the longest path and value */
	memset(&r, 0, sizeof(r));
	r.entry[0] = rt_entry("", true, "");
	memset(r.entry[0].path, 'p', PATH_MAX_LEN - 1);
	rt_value(&r.entry[0], "k", "");
	memset(r.entry[0].value[0].old, 'v', RECORD_VALUE_LEN - 1);
	r.count = 1;
	HW_CHECK(record_save("long", &r) == ERR_OK, "the longest: save failed");
	rt_same("the longest path and value", "long", &r);
	return (hw_done());
}
