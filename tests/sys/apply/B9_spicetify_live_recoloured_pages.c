/* B9: when devtools_evaluate reports n > 0 pages, out gets "recoloured <n>
** Spotify page(s) live"; an error from devtools_evaluate is not an error. */
#include "spicetify_test.h"

static uint32_t	g_pages;
static t_err	g_err;
static uint16_t	g_port;
static char		g_match[32];
static char		g_expr[AS_JS_CAP];

t_err	devtools_evaluate(uint16_t port, const char *match, const char *expr,
	uint32_t *ok_pages)
{
	g_port = port;
	snprintf(g_match, sizeof(g_match), "%s", match);
	snprintf(g_expr, sizeof(g_expr), "%s", expr);
	*ok_pages = g_pages;
	return (g_err);
}

int	main(void)
{
	t_schemes	a;
	t_schemes	b;
	t_tlog		t;
	char		ini[PATH_MAX_LEN];
	char		css[PATH_MAX_LEN];
	char		js[AS_JS_CAP];
	char		want[2 * PATH_MAX_LEN + 256];

	hw_session_begin();
	as_file_path(ini, sizeof(ini), "color.ini");
	as_file_path(css, sizeof(css), "user.css");
	/* 1. 2 pages recoloured live */
	g_pages = 2;
	g_err = ERR_OK;
	a = at_single(12);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &a, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(g_port == SPICETIFY_DEVTOOLS_PORT, "wrong DevTools port");
	HW_CHECK(strcmp(g_match, "xpui") == 0, "match is not \"xpui\"");
	as_live_js(&a, SIDE_DARK, js, sizeof(js));
	HW_CHECK(at_same(g_expr, js, "expr"), "expr is not spicetify_live_js");
	snprintf(want, sizeof(want),
		"wrote %s\nwrote %s\nran %s\nran %s\n"
		"recoloured 2 Spotify page(s) live\n",
		ini, css, AS_ACT_CONFIG, AS_ACT_BACKUP);
	HW_CHECK(at_same(t.log.out.data, want, "out (2 pages)"),
		"out does not end with the recoloured line");
	/* 2. devtools_evaluate error is ignored */
	g_pages = 0;
	g_err = ERR_IO;
	b = at_single(13);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &b, &t.log) == ERR_OK,
		"devtools error made apply_run fail");
	HW_CHECK(t.log.err.len == 0, "devtools error wrote to err");
	HW_CHECK(!t.log.reload_failed, "devtools error set reload_failed");
	return (hw_done());
}
