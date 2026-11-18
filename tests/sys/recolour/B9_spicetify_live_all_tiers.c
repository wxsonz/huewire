/* B9: spicetify named and upto below TIER_ALL calls apply_live (one
** devtools line recorded, no spicetify exec, no files written); at
** TIER_ALL it calls apply_run (files written and spicetify actions
** recorded). */
#include "recolour_test.h"
#include "core/spicetify/spicetify.h"
#include "core/text/text.h"
#include "sys/devtools/devtools.h"

#define B9_JS_CAP 4096

static void	spice_file_path(char *buf, size_t cap, const char *name)
{
	snprintf(buf, cap, "%s/spicetify/Themes/huewire/%s",
		getenv("XDG_CONFIG_HOME"), name);
}

static void	spice_want_devtools(const t_schemes *s, char *buf, size_t cap)
{
	t_target_in	in;
	char		js_buf[B9_JS_CAP];
	t_text		js;

	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_CONFIG] = getenv("XDG_CONFIG_HOME");
	in.pair_side = SIDE_DARK;
	js = text_init(js_buf, sizeof(js_buf));
	HW_CHECK(spicetify_live_js(&in, &js) == ERR_OK,
		"spicetify_live_js failed");
	snprintf(buf, cap, "devtools 127.0.0.1:%u xpui %s\n",
		(unsigned)SPICETIFY_DEVTOOLS_PORT, js_buf);
}

static void	check_live_tier(t_tier tier, const t_schemes *s, const char *what)
{
	t_tlog	t;
	char	ini[PATH_MAX_LEN];
	char	css[PATH_MAX_LEN];
	char	want[B9_JS_CAP + 128];
	char	*rec;
	size_t	len;

	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(recolour_run(tier, s, &t.log) == ERR_OK, what);
	HW_CHECK(t.err[0] == '\0' && !t.log.reload_failed,
		"live tier set err or reload_failed");
	HW_CHECK(t.out[0] == '\0', "live tier wrote to out when recording");
	spice_file_path(ini, sizeof(ini), "color.ini");
	spice_file_path(css, sizeof(css), "user.css");
	HW_CHECK(!at_exists(ini) && !at_exists(css),
		"live tier wrote spicetify files");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL, "live tier did not record anything");
	if (rec != NULL)
	{
		spice_want_devtools(s, want, sizeof(want));
		HW_CHECK(strstr(rec, "spicetify") == NULL,
			"live tier recorded a spicetify exec");
		HW_CHECK(at_same(rec, want, what),
			"live tier did not record the one devtools line");
		free(rec);
	}
}

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		ini[PATH_MAX_LEN];
	char		css[PATH_MAX_LEN];
	char		want_dt[B9_JS_CAP + 128];
	char		*rec;
	size_t		len;

	hw_session_begin();
	at_write_config("targets = [\"spicetify\"]\n");
	s = at_single(25);
	/* 1. TIER_LIVE and TIER_SETTLED: apply_live alone */
	check_live_tier(TIER_LIVE, &s, "TIER_LIVE");
	check_live_tier(TIER_SETTLED, &s, "TIER_SETTLED");

	/* 2. TIER_ALL: apply_run (writes files, records spicetify actions) */
	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_OK,
		"TIER_ALL not ERR_OK");
	HW_CHECK(t.err[0] == '\0' && !t.log.reload_failed,
		"TIER_ALL set err or reload_failed");
	spice_file_path(ini, sizeof(ini), "color.ini");
	spice_file_path(css, sizeof(css), "user.css");
	HW_CHECK(at_exists(ini) && at_exists(css),
		"TIER_ALL did not write spicetify files");
	HW_CHECK(rt_lines(t.out, "spicetify: wrote ") == 2,
		"TIER_ALL did not print two wrote lines");
	HW_CHECK(rt_lines(t.out, "spicetify: ran ") == 2,
		"TIER_ALL did not print two ran lines");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL, "TIER_ALL did not record");
	if (rec != NULL)
	{
		spice_want_devtools(&s, want_dt, sizeof(want_dt));
		HW_CHECK(strstr(rec, "spicetify -q -n config current_theme "
				"huewire color_scheme huewire\n") != NULL,
			"TIER_ALL did not record spicetify config");
		HW_CHECK(strstr(rec, "spicetify -q -n backup apply\n") != NULL,
			"TIER_ALL did not record spicetify backup apply");
		HW_CHECK(strstr(rec, want_dt) != NULL,
			"TIER_ALL did not record devtools line");
		free(rec);
	}
	hw_session_end();

	/* 3. TIER_LIVE with tmux + spicetify: both run at their live modes */
	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"spicetify\"]\n");
	s = at_single(26);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_LIVE, &s, &t.log) == ERR_OK,
		"mixed TIER_LIVE failed");
	HW_CHECK(rt_lines(t.out, "tmux: wrote ") == 1
		&& rt_lines(t.out, "tmux: ran ") == 1,
		"mixed TIER_LIVE did not run tmux");
	HW_CHECK(rt_lines(t.out, "spicetify: ") == 0,
		"mixed TIER_LIVE wrote spicetify files or actions");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL, "mixed TIER_LIVE did not record");
	if (rec != NULL)
	{
		spice_want_devtools(&s, want_dt, sizeof(want_dt));
		HW_CHECK(strstr(rec, "tmux source-file ") != NULL,
			"mixed TIER_LIVE missing tmux record");
		HW_CHECK(strstr(rec, "spicetify -q") == NULL,
			"mixed TIER_LIVE ran spicetify exec");
		HW_CHECK(strstr(rec, want_dt) != NULL,
			"mixed TIER_LIVE missing devtools line");
		free(rec);
	}
	hw_session_end();
	return (hw_done());
}
