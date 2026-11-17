/* B6, B9 (B1 for spicetify): first run writes color.ini and user.css with
** spicetify_render's bytes, prints their "wrote" lines and the two "ran"
** lines, and records the two spicetify actions followed by the devtools line
** (both single scheme and a pair with kde_side). */
#include "spicetify_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		ini[PATH_MAX_LEN];
	char		css[PATH_MAX_LEN];
	char		want_out[2 * PATH_MAX_LEN + 256];
	char		want_rec[AS_JS_CAP + 512];
	char		*rec;
	size_t		len;

	hw_session_begin();
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	as_file_path(ini, sizeof(ini), "color.ini");
	as_file_path(css, sizeof(css), "user.css");
	snprintf(want_out, sizeof(want_out),
		"wrote %s\nwrote %s\nran %s\nran %s\n",
		ini, css, AS_ACT_CONFIG, AS_ACT_BACKUP);
	HW_CHECK(at_same(t.log.out.data, want_out, "out"),
		"out is not two wrote lines then two ran lines");
	rbuf = as_render(&s, SIDE_DARK, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "spicetify_render did not give 2 files");
	HW_CHECK(at_on_disk(&r), "files on disk are not spicetify_render's bytes");
	free(rbuf);
	as_want_record(&s, SIDE_DARK, AS_ACT_BACKUP, want_rec, sizeof(want_rec));
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, want_rec, "record"),
		"record is not the two spicetify actions then the devtools line");
	free(rec);
	/* pair with kde_side = "light" uses the light side */
	unlink(getenv("HUEWIRE_RECORD"));
	at_write_config("kde_side = \"light\"\n");
	s = at_pair(11, 22);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_OK,
		"pair apply_run is not ERR_OK");
	rbuf = as_render(&s, SIDE_LIGHT, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(at_on_disk(&r), "pair with kde_side light did not write light");
	free(rbuf);
	as_want_record(&s, SIDE_LIGHT, AS_ACT_BACKUP, want_rec, sizeof(want_rec));
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, want_rec, "pair record"),
		"pair record does not hold light side's devtools line");
	free(rec);
	return (hw_done());
}
