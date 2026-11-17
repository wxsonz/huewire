/* B1: three themes (dark warm, dark blue, light) in browse order, all fields
** matching scheme_build and catalog_tint, plus broken files counted in
** skipped. sys/browse/CONTRACT.md */
#include "browse_test.h"

static void	check_entry(const t_entry *e, const char *want_name,
	t_accent accent, t_tint want_tint, bool want_dark)
{
	t_raw		raw;
	t_scheme	scheme;
	double		want_hue;
	t_tint		got_tint;
	char		msg[256];

	snprintf(msg, sizeof(msg), "name %s, want %s", e->item.name, want_name);
	HW_CHECK(strcmp(e->item.name, want_name) == 0, msg);
	HW_CHECK(library_load(want_name, &raw) == ERR_OK, "library_load");
	HW_CHECK(scheme_build(&raw, accent, &scheme) == ERR_OK, "scheme_build");
	HW_CHECK(e->item.is_dark == want_dark && e->item.is_dark == scheme.is_dark,
		"is_dark matches scheme");
	HW_CHECK(memcmp(&e->item.bg, &scheme.role[ROLE_BG], sizeof(t_rgb)) == 0,
		"item.bg equals ROLE_BG");
	HW_CHECK(memcmp(&e->fg, &scheme.role[ROLE_FG], sizeof(t_rgb)) == 0,
		"fg equals ROLE_FG");
	HW_CHECK(memcmp(e->ansi, scheme.ansi, sizeof(e->ansi)) == 0,
		"ansi matches scheme");
	got_tint = catalog_tint(e->item.bg, &want_hue);
	HW_CHECK(got_tint == want_tint && e->item.tint == want_tint,
		"tint matches catalog_tint");
	HW_CHECK(e->item.hue_deg == want_hue, "hue_deg matches catalog_tint");
}

static void	write_bytes(int kind, const char *name, const char *data, size_t n)
{
	char	path[BT_PATH];
	FILE	*f;

	bt_mkdirs(g_bt_dir[kind]);
	bt_in(path, sizeof(path), kind, name);
	f = fopen(path, "wb");
	if (f == NULL || fwrite(data, 1, n, f) != n || fclose(f) != 0)
	{
		perror("test setup: write_bytes");
		exit(2);
	}
}

int	main(void)
{
	t_browse	b;
	t_browse	zero;
	t_err		err;
	char		msg[128];

	bt_session();
	/* alphabetical order is a_light, broken_nul, m_blue_dark, z_warm_dark */
	bt_write(BT_CONFIG, "z_warm_dark",
		"background = #1e1b18\n"
		"foreground = #e6e0da\n"
		"palette = 0=#111111\n"
		"palette = 4=#2255aa\n");
	bt_write(BT_DATA, "m_blue_dark",
		"background = #0a1428\n"
		"foreground = #dce6f5\n"
		"palette = 0=#050810\n"
		"palette = 1=#cc3344\n");
	bt_write(BT_DIRS1, "a_light",
		"background = #f4f4f2\n"
		"foreground = #222222\n"
		"palette = 0=#222222\n"
		"palette = 2=#228833\n");
	write_bytes(BT_CONFIG, "broken_nul", "bad\0theme", 9);

	memset(&b, 0x5a, sizeof(b));
	err = browse_build(ACCENT_RED, &b);
	snprintf(msg, sizeof(msg), "browse_build got %s, want ERR_OK",
		bt_err(err));
	HW_CHECK(err == ERR_OK, msg);
	HW_CHECK(b.count == 3, "count is 3");
	HW_CHECK(b.skipped == 1, "skipped is 1 (broken file)");
	if (b.count == 3)
	{
		check_entry(&b.entry[0], "z_warm_dark", ACCENT_RED, TINT_WARM, true);
		check_entry(&b.entry[1], "m_blue_dark", ACCENT_RED, TINT_BLUE, true);
		check_entry(&b.entry[2], "a_light", ACCENT_RED, TINT_WARM, false);
	}
	browse_free(&b);
	memset(&zero, 0, sizeof(zero));
	HW_CHECK(memcmp(&b, &zero, sizeof(b)) == 0, "browse_free zeroes *b");
	browse_free(&b);
	HW_CHECK(memcmp(&b, &zero, sizeof(b)) == 0, "second browse_free safe");
	return (hw_done());
}
