/* B6, B9 (B3 for spicetify): a second run with a new scheme changes only
** color.ini (user.css is constant): only color.ini gets a "wrote" line,
** user.css is untouched, and both actions plus the live step still run. */
#include "spicetify_test.h"

int	main(void)
{
	t_schemes	a;
	t_schemes	b;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	ino_t		ino[RENDER_FILES_MAX];
	char		ini[PATH_MAX_LEN];
	char		want_out[PATH_MAX_LEN + 256];
	char		want_rec[AS_JS_CAP + 512];
	char		*rec;
	size_t		len;

	hw_session_begin();
	a = at_single(1);
	b = at_single(2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &a, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = as_render(&b, SIDE_DARK, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	at_age_all(&r, ino);
	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &b, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	as_file_path(ini, sizeof(ini), "color.ini");
	snprintf(want_out, sizeof(want_out), "wrote %s\nran %s\nran %s\n",
		ini, AS_ACT_CONFIG, AS_ACT_BACKUP);
	HW_CHECK(at_same(t.log.out.data, want_out, "out"),
		"out is not wrote color.ini only, then the two ran lines");
	HW_CHECK(at_untouched(render_path(&r, 1), ino[1]),
		"user.css was rewritten when its bytes did not change");
	HW_CHECK(at_on_disk(&r), "files on disk are not the new scheme's bytes");
	as_want_record(&b, SIDE_DARK, AS_ACT_BACKUP, want_rec, sizeof(want_rec));
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, want_rec, "record"),
		"record does not hold the two actions and the new devtools line");
	free(rec);
	free(rbuf);
	return (hw_done());
}
