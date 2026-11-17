/* B9: config-xpui.ini is read into prev[0]: without it (or with an empty
** version), the second action is "spicetify -q -n backup apply"; with
** "[Backup]\nversion = 1\n", the second action is "spicetify -q -n refresh". */
#include "spicetify_test.h"

#define INI_BACKED_UP "[Backup]\nversion = 1\n"

int	main(void)
{
	t_schemes	a;
	t_schemes	b;
	t_tlog		t;
	char		ini[PATH_MAX_LEN];
	char		css[PATH_MAX_LEN];
	char		want_out[2 * PATH_MAX_LEN + 256];
	char		want_rec[AS_JS_CAP + 512];
	char		*rec;
	size_t		len;

	hw_session_begin();
	as_file_path(ini, sizeof(ini), "color.ini");
	as_file_path(css, sizeof(css), "user.css");
	/* 1. no config-xpui.ini: prev[0] is NULL -> backup apply */
	a = at_single(10);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &a, &t.log) == ERR_OK,
		"run without config-xpui.ini is not ERR_OK");
	snprintf(want_out, sizeof(want_out),
		"wrote %s\nwrote %s\nran %s\nran %s\n",
		ini, css, AS_ACT_CONFIG, AS_ACT_BACKUP);
	HW_CHECK(at_same(t.log.out.data, want_out, "out (no config-xpui.ini)"),
		"without config-xpui.ini, out did not run backup apply");
	as_want_record(&a, SIDE_DARK, AS_ACT_BACKUP, want_rec, sizeof(want_rec));
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, want_rec, "record (no ini)"),
		"without config-xpui.ini, record did not hold backup apply + devtools");
	free(rec);
	/* 2. config-xpui.ini with [Backup] version = 1 -> refresh */
	unlink(getenv("HUEWIRE_RECORD"));
	as_put_ini(INI_BACKED_UP, strlen(INI_BACKED_UP));
	b = at_single(20);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &b, &t.log) == ERR_OK,
		"run with [Backup] version = 1 is not ERR_OK");
	snprintf(want_out, sizeof(want_out), "wrote %s\nran %s\nran %s\n",
		ini, AS_ACT_CONFIG, AS_ACT_REFRESH);
	HW_CHECK(at_same(t.log.out.data, want_out, "out (backed up)"),
		"with [Backup] version = 1, out did not run refresh");
	as_want_record(&b, SIDE_DARK, AS_ACT_REFRESH, want_rec, sizeof(want_rec));
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, want_rec, "record (backed up)"),
		"with [Backup] version = 1, record did not hold refresh + devtools");
	free(rec);
	return (hw_done());
}
