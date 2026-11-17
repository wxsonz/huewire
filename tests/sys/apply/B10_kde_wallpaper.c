/* B10: kde_wallpaper true records the qdbus6 line after the actions (using
** the picked side's bg), records nothing when up to date, and with fake
** qdbus6/busctl tools adds "wallpaper <#rrggbb> on <n> desktop(s)" to out. */
#include "kde_test.h"

static void	format_hex(t_rgb bg, char *hex, size_t cap)
{
	snprintf(hex, cap, "#%02x%02x%02x",
		(unsigned)bg.r, (unsigned)bg.g, (unsigned)bg.b);
}

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		qline[AK_JS_CAP + 256];
	char		want_rec[AK_JS_CAP + 512];
	char		*rec;
	size_t		len;
	char		bin[600];
	char		ran_busctl[700];
	char		body[1024];
	char		hex[8];
	char		want_msg[128];
	char		*blog;

	hw_session_begin();
	at_write_config("kde_wallpaper = true\n");
	ak_put_state("BreezeDark", "Breeze");
	/* 1. single theme with HUEWIRE_RECORD: records apply lines + qdbus6 */
	s = at_single(6);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK, "first run");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	ak_qdbus_line(&s, SIDE_DARK, qline, sizeof(qline));
	snprintf(want_rec, sizeof(want_rec),
		"plasma-apply-colorscheme HuewireA\n"
		"plasma-apply-desktoptheme HuewireA\n%s", qline);
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, want_rec, "single record"),
		"record is not the two apply lines then qdbus6");
	free(rec);
	/* 2. same theme with HuewireA active: up to date, records nothing */
	ak_put_state("HuewireA", "HuewireA");
	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK, "up to date run");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "up to date out"),
		"out is not up to date");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"qdbus6 recorded on up-to-date run");
	/* 3. pair with kde_side = "light": qdbus6 uses light side's bg */
	at_write_config("kde_side = \"light\"\nkde_wallpaper = true\n");
	s = at_pair(14, 28);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK, "pair light run");
	ak_qdbus_line(&s, SIDE_LIGHT, qline, sizeof(qline));
	snprintf(want_rec, sizeof(want_rec),
		"plasma-apply-colorscheme HuewireB\n"
		"plasma-apply-desktoptheme HuewireB\n%s", qline);
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, want_rec, "pair light record"),
		"pair light did not record light side's qdbus6 line");
	free(rec);
	/* 4. fake qdbus6/busctl tools: out gets "wallpaper #rrggbb on 2 desktop(s)" */
	ak_put_state("HuewireB", "HuewireB");
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	snprintf(ran_busctl, sizeof(ran_busctl), "%s/busctl-ran", g_hw_session);
	ak_mkdir_p(bin);
	ak_make_tool(bin, "plasma-apply-colorscheme", "exit 0");
	ak_make_tool(bin, "plasma-apply-desktoptheme", "exit 0");
	ak_make_tool(bin, "qdbus6", "printf '0,1\\n'\nexit 0");
	snprintf(body, sizeof(body),
		"printf '%%s\\n' \"$*\" >> '%s'\nexit 0", ran_busctl);
	ak_make_tool(bin, "busctl", body);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
	s = at_pair(19, 31);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK, "fake tools run");
	format_hex(s.scheme[0].role[ROLE_BG], hex, sizeof(hex));
	snprintf(want_msg, sizeof(want_msg),
		"wallpaper %s on 2 desktop(s)\n", hex);
	HW_CHECK(strstr(t.log.out.data, want_msg) != NULL,
		"out does not hold wallpaper <hex> on 2 desktop(s)");
	blog = at_read(ran_busctl, &len);
	HW_CHECK(blog != NULL && strstr(blog, hex) != NULL,
		"busctl did not receive #rrggbb");
	free(blog);
	return (hw_done());
}
