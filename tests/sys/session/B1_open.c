/* B1: open with $HW_THEMES and a saved "Kanso Ink": count > 800,
** start_index is Kanso Ink's; a saved pair: its dark theme's; nothing saved
** or a name not listed: 0. A refused config: its error, zeroed. */
#include "session_test.h"

static int	is_all_zero(const void *p, size_t n)
{
	const unsigned char	*b;
	size_t				i;

	b = p;
	for (i = 0; i < n; i++)
	{
		if (b[i] != 0)
			return (0);
	}
	return (1);
}

static uint32_t	find_light_index(const t_browse *b)
{
	uint32_t	i;

	for (i = 0; i < b->count; i++)
	{
		if (!b->entry[i].item.is_dark)
			return (i);
	}
	return (b->count);
}

int	main(void)
{
	const char	*themes;
	char		dir[ST_PATH];
	char		link[ST_PATH + 16];
	t_session	s;
	t_tlog		t;
	t_choice	c;
	uint32_t	kanso;
	uint32_t	light;
	t_config	cfg;
	char		ebuf[AT_ERR_CAP];
	t_text		etxt;
	t_err		want;

	themes = st_hw_themes();
	hw_session_begin();
	snprintf(dir, sizeof(dir), "%s/hw_data/ghostty", g_hw_session);
	st_mkdirs(dir);
	snprintf(link, sizeof(link), "%s/themes", dir);
	if (symlink(themes, link) != 0)
		return (2);
	snprintf(dir, sizeof(dir), "%s/hw_data", g_hw_session);
	setenv("XDG_DATA_DIRS", dir, 1);

	/* 1. nothing saved: count > 800, start_index is 0 */
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open with nothing saved");
	HW_CHECK(s.browse.count > 800, "count > 800");
	HW_CHECK(s.start.count == 0, "start.count == 0");
	HW_CHECK(s.start_index == 0, "start_index == 0 when nothing saved");
	kanso = browse_find(&s.browse, "Kanso Ink");
	HW_CHECK(kanso < s.browse.count, "Kanso Ink listed in HW_THEMES");
	light = find_light_index(&s.browse);
	HW_CHECK(light < s.browse.count, "a light theme listed in HW_THEMES");
	session_close(&s);

	/* 2. saved "Kanso Ink": start_index is Kanso Ink's */
	memset(&c, 0, sizeof(c));
	c.count = 1;
	snprintf(c.name[0], sizeof(c.name[0]), "Kanso Ink");
	HW_CHECK(state_save(&c) == ERR_OK, "state_save Kanso Ink");
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open with Kanso Ink");
	HW_CHECK(s.browse.count > 800, "count > 800");
	HW_CHECK(s.start.count == 1 && strcmp(s.start.name[0], "Kanso Ink") == 0,
		"start holds Kanso Ink");
	HW_CHECK(s.start_index == kanso, "start_index is Kanso Ink's");

	/* 3. saved pair: start_index is the dark theme's */
	c.count = 2;
	snprintf(c.name[0], sizeof(c.name[0]), "%s",
		s.browse.entry[light].item.name);
	snprintf(c.name[1], sizeof(c.name[1]), "Kanso Ink");
	session_close(&s);
	HW_CHECK(state_save(&c) == ERR_OK, "state_save pair");
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open with pair");
	HW_CHECK(s.start.count == 2, "start.count == 2");
	HW_CHECK(s.start_index == kanso, "pair start_index is dark theme's");

	/* 4. pair whose dark theme is not listed falls back to light */
	snprintf(c.name[1], sizeof(c.name[1]), "no-such-dark-theme");
	session_close(&s);
	HW_CHECK(state_save(&c) == ERR_OK, "state_save unlisted dark");
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open with unlisted dark");
	HW_CHECK(s.start_index == light, "pair fallback start_index is light's");
	session_close(&s);

	/* 5. single unlisted theme: start_index is 0 */
	c.count = 1;
	snprintf(c.name[0], sizeof(c.name[0]), "no-such-theme");
	HW_CHECK(state_save(&c) == ERR_OK, "state_save unlisted");
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open with unlisted");
	HW_CHECK(s.start_index == 0, "unlisted start_index is 0");
	session_close(&s);

	/* 6. refused config: its error line, session zeroed */
	at_write_config("accent = \"purple\"\ntargets = [\"tmux\"]\n");
	etxt = text_init(ebuf, sizeof(ebuf));
	ebuf[0] = '\0';
	want = config_load(&cfg, &etxt);
	HW_CHECK(want != ERR_OK && etxt.len > 0, "config_load refuses");
	memset(&s, 0x5a, sizeof(s));
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == want, "open returns config error");
	HW_CHECK(strstr(t.err, ebuf) != NULL, "log->err has config_load line");
	HW_CHECK(at_one_line(&t.log.err), "log->err is one line");
	HW_CHECK(is_all_zero(&s, sizeof(s)), "session is zeroed on error");
	return (hw_done());
}
