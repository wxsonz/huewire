/* B1: each Breeze panel-background.svgz under
** /usr/share/plasma/desktoptheme/default/ strips to the exact bytes of
** gcs_ref.py strip-shadow <file>; skipped (77) when none is installed.
** core/panelsvg/CONTRACT.md */
#include "panelsvg_test.h"

static const char *const	BREEZE_DIRS[4] = {
	"widgets",
	"opaque/widgets",
	"translucent/widgets",
	"solid/widgets"
};

static size_t	read_svgz(const char *path)
{
	FILE	*f;
	size_t	n;

	f = fopen(path, "rb");
	if (f == NULL)
		return (0);
	n = fread(g_pt_in_buf, 1, sizeof(g_pt_in_buf), f);
	fclose(f);
	return (n);
}

int	main(void)
{
	int			i;
	int			found;
	char		path[PATH_MAX_LEN];
	struct stat	sb;
	size_t		in_len;
	size_t		want_len;
	t_text		work;
	t_text		out;
	t_err		err;
	int			st;

	pt_setup_env();
	hw_session_begin();
	found = 0;
	for (i = 0; i < 4; i++)
	{
		snprintf(path, sizeof(path),
			"/usr/share/plasma/desktoptheme/default/%s/panel-background.svgz",
			BREEZE_DIRS[i]);
		if (stat(path, &sb) != 0 || !S_ISREG(sb.st_mode))
			continue ;
		found++;
		st = pt_gcs_strip(path, &want_len);
		if (st == 77)
			hw_skip("gcs_ref.py: no gcs (HW_GCS)");
		HW_CHECK(st == 0 && want_len > 0, "gcs_ref.py strip-shadow failed");
		in_len = read_svgz(path);
		HW_CHECK(in_len > 0, "could not read Breeze svgz");
		work = text_init(g_pt_work_buf, sizeof(g_pt_work_buf));
		text_put(&work, "dirty");
		out = text_init(g_pt_out_buf, sizeof(g_pt_out_buf));
		text_put(&out, "prefix:");
		err = panelsvg_strip(g_pt_in_buf, in_len, &work, &out);
		HW_CHECK(err == ERR_OK, BREEZE_DIRS[i]);
		HW_CHECK(work.len == 0 && !work.full, "work->len reset on entry");
		HW_CHECK(memcmp(out.data, "prefix:", 7) == 0, "appended to out");
		HW_CHECK(pt_same_bytes(BREEZE_DIRS[i], out.data + 7, out.len - 7,
				g_pt_want_buf, want_len), BREEZE_DIRS[i]);
	}
	if (found == 0)
		hw_skip("no Breeze panel-background.svgz installed");
	return (hw_done());
}
