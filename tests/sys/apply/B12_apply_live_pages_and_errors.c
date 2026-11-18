/* B12 (pages and errors): when devtools_evaluate reports n > 0 pages,
** out gets "recoloured <n> Spotify page(s) live"; a DevTools error is not
** an error; config/input/render refusals end the call before DevTools. */
#include "spicetify_test.h"

static uint32_t	g_pages;
static t_err	g_err;
static int		g_calls;
static uint16_t	g_port;
static char		g_match[32];
static char		g_expr[AS_JS_CAP];

t_err	devtools_evaluate(uint16_t port, const char *match, const char *expr,
	uint32_t *ok_pages)
{
	g_calls++;
	g_port = port;
	snprintf(g_match, sizeof(g_match), "%s", match);
	snprintf(g_expr, sizeof(g_expr), "%s", expr);
	*ok_pages = g_pages;
	return (g_err);
}

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		js[AS_JS_CAP];
	char		*big;
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	/* 1. 2 pages recoloured live, no files written */
	g_calls = 0;
	g_pages = 2;
	g_err = ERR_OK;
	s = at_single(12);
	at_log_init(&t);
	HW_CHECK(apply_live(at_spicetify(), &s, &t.log) == ERR_OK,
		"apply_live is not ERR_OK");
	HW_CHECK(g_calls == 1, "devtools_evaluate was not called once");
	HW_CHECK(g_port == SPICETIFY_DEVTOOLS_PORT, "wrong DevTools port");
	HW_CHECK(strcmp(g_match, "xpui") == 0, "match is not \"xpui\"");
	as_live_js(&s, SIDE_DARK, js, sizeof(js));
	HW_CHECK(at_same(g_expr, js, "expr"), "expr is not spicetify_live_js");
	HW_CHECK(at_same(t.log.out.data, "recoloured 2 Spotify page(s) live\n",
		"out (2 pages)"), "out does not hold recoloured line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(as_none_written(), "apply_live wrote a file");
	/* 2. devtools_evaluate error is ignored */
	g_calls = 0;
	g_pages = 0;
	g_err = ERR_IO;
	at_log_init(&t);
	HW_CHECK(apply_live(at_spicetify(), &s, &t.log) == ERR_OK,
		"devtools error made apply_live fail");
	HW_CHECK(g_calls == 1, "devtools_evaluate was not called");
	HW_CHECK(t.log.out.len == 0, "out is not empty on devtools error");
	HW_CHECK(t.log.err.len == 0, "err is not empty on devtools error");
	HW_CHECK(!t.log.reload_failed, "devtools error set reload_failed");
	/* 3. oversized config-xpui.ini -> ERR_BAD_INPUT, no devtools call */
	big = malloc(AS_PREV_CAP + 1);
	if (big == NULL)
		hw_skip("test setup: no memory");
	memset(big, 'a', AS_PREV_CAP + 1);
	as_put_ini(big, AS_PREV_CAP + 1);
	free(big);
	g_calls = 0;
	at_log_init(&t);
	HW_CHECK(apply_live(at_spicetify(), &s, &t.log) == ERR_BAD_INPUT,
		"too-big config-xpui.ini did not return ERR_BAD_INPUT");
	as_ini_path(path, sizeof(path));
	HW_CHECK(strstr(t.log.err.data, path) != NULL,
		"err does not name config-xpui.ini");
	HW_CHECK(g_calls == 0, "devtools ran on oversized config-xpui.ini");
	/* 4. bad scheme count -> ERR_BAD_INPUT, no devtools call */
	unlink(path);
	s.count = 0;
	at_log_init(&t);
	HW_CHECK(apply_live(at_spicetify(), &s, &t.log) == ERR_BAD_INPUT,
		"count 0 did not return ERR_BAD_INPUT");
	HW_CHECK(strstr(t.log.err.data, "spicetify") != NULL,
		"err does not name spicetify");
	HW_CHECK(g_calls == 0, "devtools ran on bad scheme count");
	/* 5. refused config -> config_load error, no devtools call */
	at_write_config("accent = \"purple\"\n");
	s = at_single(12);
	at_log_init(&t);
	HW_CHECK(apply_live(at_spicetify(), &s, &t.log) == ERR_BAD_INPUT,
		"refused config did not return ERR_BAD_INPUT");
	HW_CHECK(at_one_line(&t.log.err), "refused config err is not one line");
	HW_CHECK(g_calls == 0, "devtools ran on refused config");
	return (hw_done());
}
