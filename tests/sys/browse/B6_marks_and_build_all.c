/* B6: marks_load ordering (fav in fav order, then the rest in catalog order;
** recent ones keep their catalog place, only marked), hidden left out and counted (browse_build_all
** keeps hidden in catalog place), missing marks skipped, bad marks file
** treated as no marks. sys/browse/CONTRACT.md */
#include "browse_test.h"

static void	write_marks_raw(const char *content)
{
	char	dir[BT_PATH];
	char	path[BT_PATH + 16];
	FILE	*f;

	snprintf(dir, sizeof(dir), "%s/huewire", getenv("XDG_STATE_HOME"));
	bt_mkdirs(dir);
	snprintf(path, sizeof(path), "%s/marks", dir);
	f = fopen(path, "w");
	if (f == NULL || fputs(content, f) < 0 || fclose(f) != 0)
	{
		perror("test setup: write_marks_raw");
		exit(2);
	}
}

static void	check_slots(const t_browse *b, const char *const *names,
	const t_mark *marks, uint32_t n)
{
	uint32_t	i;
	char		msg[256];

	HW_CHECK(b->count == n, "entry count matches expected");
	if (b->count != n)
		return ;
	for (i = 0; i < n; i++)
	{
		snprintf(msg, sizeof(msg), "slot %u: got '%s' mark %d, want '%s' %d",
			i, b->entry[i].item.name, (int)b->entry[i].mark,
			names[i], (int)marks[i]);
		HW_CHECK(strcmp(b->entry[i].item.name, names[i]) == 0
			&& b->entry[i].mark == marks[i], msg);
	}
}

static void	seed_order_themes(void)
{
	bt_write(BT_CONFIG, "fav_light",
		"background = #f4f4f2\nforeground = #222222\n");
	bt_write(BT_CONFIG, "fav_dark",
		"background = #1e1b18\nforeground = #e6e0da\n");
	bt_write(BT_CONFIG, "rec_new",
		"background = #f2f2f0\nforeground = #222222\n");
	bt_write(BT_CONFIG, "rec_old",
		"background = #0a1428\nforeground = #dce6f5\n");
	bt_write(BT_CONFIG, "cat_dark_warm",
		"background = #1c1916\nforeground = #e6e0da\n");
	bt_write(BT_CONFIG, "hid_dark_green",
		"background = #082410\nforeground = #dceee0\n");
	bt_write(BT_CONFIG, "cat_dark_blue",
		"background = #091326\nforeground = #dce6f5\n");
	bt_write(BT_CONFIG, "hid_light_warm",
		"background = #f0f0ee\nforeground = #222222\n");
	bt_write(BT_CONFIG, "cat_light_blue",
		"background = #dce8f8\nforeground = #1a2230\n");
}

static void	test_order_and_build_all(void)
{
	static t_marks			m;
	t_browse				b;
	static const char *const	want_names[] = {
		"fav_light", "fav_dark", "cat_dark_warm", "cat_dark_blue",
		"rec_old", "rec_new", "cat_light_blue"
	};
	static const t_mark		want_marks[] = {
		MARK_FAV, MARK_FAV, MARK_NONE, MARK_NONE,
		MARK_RECENT, MARK_RECENT, MARK_NONE
	};
	static const char *const	all_names[] = {
		"fav_light", "fav_dark", "cat_dark_warm", "hid_dark_green",
		"cat_dark_blue", "rec_old", "rec_new",
		"hid_light_warm", "cat_light_blue"
	};
	static const t_mark		all_marks[] = {
		MARK_FAV, MARK_FAV, MARK_NONE, MARK_HIDDEN,
		MARK_NONE, MARK_RECENT, MARK_RECENT,
		MARK_HIDDEN, MARK_NONE
	};

	bt_session();
	seed_order_themes();
	memset(&m, 0, sizeof(m));
	m.nfav = 3;
	snprintf(m.fav[0], NAME_MAX_LEN, "fav_light");
	snprintf(m.fav[1], NAME_MAX_LEN, "missing_fav");
	snprintf(m.fav[2], NAME_MAX_LEN, "fav_dark");
	m.nrecent = 4;
	snprintf(m.recent[0], NAME_MAX_LEN, "fav_dark");
	snprintf(m.recent[1], NAME_MAX_LEN, "rec_new");
	snprintf(m.recent[2], NAME_MAX_LEN, "missing_rec");
	snprintf(m.recent[3], NAME_MAX_LEN, "rec_old");
	m.nhidden = 3;
	snprintf(m.hidden[0], NAME_MAX_LEN, "missing_hid");
	snprintf(m.hidden[1], NAME_MAX_LEN, "hid_dark_green");
	snprintf(m.hidden[2], NAME_MAX_LEN, "hid_light_warm");
	HW_CHECK(marks_save(&m) == ERR_OK, "marks_save");

	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK, "browse_build");
	HW_CHECK(b.hidden == 2, "hidden count is 2");
	HW_CHECK(b.skipped == 0, "skipped is 0");
	check_slots(&b, want_names, want_marks, 7);
	HW_CHECK(browse_find(&b, "hid_dark_green") == b.count,
		"hidden dark not listed");
	HW_CHECK(browse_find(&b, "hid_light_warm") == b.count,
		"hidden light not listed");
	HW_CHECK(browse_find(&b, "missing_fav") == b.count,
		"missing fav not listed");
	browse_free(&b);

	HW_CHECK(browse_build_all(ACCENT_BLUE, &b) == ERR_OK,
		"browse_build_all");
	HW_CHECK(b.hidden == 0, "build_all hidden count is 0");
	HW_CHECK(b.skipped == 0, "build_all skipped is 0");
	check_slots(&b, all_names, all_marks, 9);
	browse_free(&b);
}

static void	test_all_hidden_and_bad_marks(void)
{
	t_browse				b;
	static const char *const	names[] = {"alpha_dark", "beta_light"};
	static const t_mark		hid_marks[] = {MARK_HIDDEN, MARK_HIDDEN};
	static const t_mark		none_marks[] = {MARK_NONE, MARK_NONE};

	bt_session();
	bt_write(BT_CONFIG, "alpha_dark",
		"background = #1e1b18\nforeground = #e6e0da\n");
	bt_write(BT_CONFIG, "beta_light",
		"background = #f4f4f2\nforeground = #222222\n");
	write_marks_raw("hidden alpha_dark\nhidden beta_light\n");

	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK,
		"all hidden: browse_build");
	HW_CHECK(b.count == 0 && b.hidden == 2 && b.skipped == 0,
		"all hidden: count 0, hidden 2");
	HW_CHECK(b.names == NULL && b.entry == NULL,
		"all hidden: no memory held");
	browse_free(&b);

	HW_CHECK(browse_build_all(ACCENT_BLUE, &b) == ERR_OK,
		"all hidden: browse_build_all");
	HW_CHECK(b.hidden == 0, "all hidden build_all: hidden 0");
	check_slots(&b, names, hid_marks, 2);
	browse_free(&b);

	write_marks_raw("not a valid marks line\n");
	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK,
		"bad marks: browse_build");
	HW_CHECK(b.hidden == 0, "bad marks: hidden 0");
	check_slots(&b, names, none_marks, 2);
	browse_free(&b);

	HW_CHECK(browse_build_all(ACCENT_BLUE, &b) == ERR_OK,
		"bad marks: browse_build_all");
	HW_CHECK(b.hidden == 0, "bad marks build_all: hidden 0");
	check_slots(&b, names, none_marks, 2);
	browse_free(&b);
}

static void	test_overlap_and_duplicate_lines(void)
{
	t_browse				b;
	static const char *const	want_names[] = {"t_fav_hid", "t_plain"};
	static const t_mark		want_marks[] = {MARK_FAV, MARK_NONE};
	static const char *const	all_names[] = {
		"t_fav_hid", "t_rec_hid", "t_plain"
	};
	static const t_mark		all_marks[] = {
		MARK_FAV, MARK_HIDDEN, MARK_NONE
	};

	bt_session();
	bt_write(BT_CONFIG, "t_fav_hid",
		"background = #f4f4f2\nforeground = #222222\n");
	bt_write(BT_CONFIG, "t_rec_hid",
		"background = #1e1b18\nforeground = #e6e0da\n");
	bt_write(BT_CONFIG, "t_plain",
		"background = #0a1428\nforeground = #dce6f5\n");
	write_marks_raw(
		"fav t_fav_hid\n"
		"fav t_fav_hid\n"
		"hidden t_fav_hid\n"
		"recent t_rec_hid\n"
		"hidden t_rec_hid\n");

	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK,
		"overlap: browse_build");
	HW_CHECK(b.hidden == 1, "overlap: hidden 1");
	check_slots(&b, want_names, want_marks, 2);
	browse_free(&b);

	HW_CHECK(browse_build_all(ACCENT_BLUE, &b) == ERR_OK,
		"overlap: browse_build_all");
	HW_CHECK(b.hidden == 0, "overlap build_all: hidden 0");
	check_slots(&b, all_names, all_marks, 3);
	browse_free(&b);
}

int	main(void)
{
	test_order_and_build_all();
	test_all_hidden_and_bad_marks();
	test_overlap_and_duplicate_lines();
	return (hw_done());
}
