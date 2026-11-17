/* B3: drop removes the folder; load after drop: count 0; drop twice:
** ERR_OK. Two apps' records don't touch each other. install/ goes when it
** is empty. sys/record/CONTRACT.md */
#include "record_test.h"

int	main(void)
{
	t_record	a;
	t_record	b;
	char		path[1024];
	char		keep[64];
	char		msg[256];
	t_text		out;
	t_err		err;

	hw_session_begin();
	memset(&a, 0, sizeof(a));
	a.entry[0] = rt_entry("/a", true, "");
	a.count = 1;
	memset(&b, 0, sizeof(b));
	b.entry[0] = rt_entry("/b", false, "");
	rt_value(&b.entry[0], "k", "v");
	b.count = 1;
	HW_CHECK(record_save("one", &a) == ERR_OK, "save one failed");
	HW_CHECK(record_keep("one", 0, "one's bytes", 11) == ERR_OK, "keep one");
	HW_CHECK(record_save("two", &b) == ERR_OK, "save two failed");
	HW_CHECK(record_keep("two", 0, "two's", 5) == ERR_OK, "keep two");
	rt_same("one", "one", &a);
	rt_same("two", "two", &b);
	/* 1. drop one: two stays whole */
	err = record_drop("one");
	snprintf(msg, sizeof(msg), "drop one got %s", rt_err(err));
	HW_CHECK(err == ERR_OK, msg);
	rt_path("one", NULL, path, sizeof(path));
	HW_CHECK(!rt_exists(path), "one's folder is still there");
	rt_loads("load after drop", "one", &a, ERR_OK);
	HW_CHECK(a.count == 0, "load after drop: count is not 0");
	rt_same("two after drop one", "two", &b);
	out = text_init(keep, sizeof(keep));
	HW_CHECK(record_original("two", 0, &out) == ERR_OK && out.len == 5
		&& strcmp(keep, "two's") == 0, "two's orig changed");
	HW_CHECK(record_original("one", 0, &out) == ERR_NOT_FOUND,
		"one's orig is still there");
	/* 2. drop twice; the last drop takes install/ with it */
	HW_CHECK(record_drop("one") == ERR_OK, "drop one twice failed");
	rt_path("two", NULL, path, sizeof(path));
	HW_CHECK(rt_exists(path), "install/ went while two was in it");
	HW_CHECK(record_drop("two") == ERR_OK, "drop two failed");
	snprintf(path, sizeof(path), "%s/huewire/install",
		getenv("XDG_STATE_HOME"));
	HW_CHECK(!rt_exists(path), "install/ is still there, empty");
	HW_CHECK(rt_exists(getenv("XDG_STATE_HOME")), "the state folder went");
	HW_CHECK(record_drop("two") == ERR_OK, "drop with no install/ failed");
	return (hw_done());
}
