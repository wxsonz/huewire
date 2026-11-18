/* B12 (HUEWIRE_RECORD): apply_live(spicetify) records exactly one
** "devtools 127.0.0.1:9223 xpui <expr>" line whose expr equals what
** apply_run records for the same schemes, writes no file and runs no
** action; tmux gives ERR_BAD_INPUT with an empty record. */
#include "spicetify_test.h"

/* extract the devtools line recorded by apply_run for s (with optional cfg) */
static void	run_devtools_line(const t_schemes *s, const char *cfg_text,
				char *line, size_t cap)
{
	t_tlog		t;
	char		*rec;
	size_t		len;
	const char	*p;
	const char	*nl;

	hw_session_begin();
	if (cfg_text != NULL)
		at_write_config(cfg_text);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL, "apply_run did not record anything");
	line[0] = '\0';
	if (rec != NULL)
	{
		p = strstr(rec, "devtools ");
		HW_CHECK(p != NULL, "apply_run record has no devtools line");
		if (p != NULL)
		{
			nl = strchr(p, '\n');
			HW_CHECK(nl != NULL, "devtools line has no newline");
			if (nl != NULL)
				snprintf(line, cap, "%.*s\n", (int)(nl - p), p);
		}
		free(rec);
	}
	hw_session_end();
}

static void	check_live(const t_schemes *s, const char *cfg_text,
				const char *what)
{
	char	want[AS_JS_CAP + 128];
	t_tlog	t;
	char	*rec;
	size_t	len;

	run_devtools_line(s, cfg_text, want, sizeof(want));
	hw_session_begin();
	if (cfg_text != NULL)
		at_write_config(cfg_text);
	at_log_init(&t);
	HW_CHECK(apply_live(at_spicetify(), s, &t.log) == ERR_OK,
		"apply_live is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "apply_live wrote to err");
	HW_CHECK(!t.log.reload_failed, "apply_live set reload_failed");
	HW_CHECK(t.log.out.len == 0, "apply_live wrote to out");
	HW_CHECK(as_none_written(), "apply_live wrote a spicetify file");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL, "apply_live did not record a devtools line");
	if (rec != NULL)
	{
		HW_CHECK(strncmp(rec, "devtools 127.0.0.1:9223 xpui ", 29) == 0,
			"record line does not start with devtools 127.0.0.1:9223 xpui");
		HW_CHECK(len > 0 && rec[len - 1] == '\n'
			&& strchr(rec, '\n') == rec + len - 1,
			"record does not hold exactly one line");
		HW_CHECK(at_same(rec, want, what),
			"apply_live expr does not match apply_run");
		free(rec);
	}
	hw_session_end();
}

int	main(void)
{
	t_schemes	s;
	t_tlog		t;

	s = at_single(5);
	check_live(&s, NULL, "single");
	s = at_pair(11, 22);
	check_live(&s, "kde_side = \"light\"\n", "pair light");
	/* non-spicetify target: ERR_BAD_INPUT, nothing done, empty record */
	hw_session_begin();
	at_log_init(&t);
	HW_CHECK(apply_live(at_tmux(), &s, &t.log) == ERR_BAD_INPUT,
		"tmux: apply_live is not ERR_BAD_INPUT");
	HW_CHECK(t.log.out.len == 0, "tmux: out is not empty");
	HW_CHECK(t.log.err.len == 0, "tmux: err is not empty");
	HW_CHECK(!t.log.reload_failed, "tmux: reload_failed is set");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"tmux: record is not empty");
	return (hw_done());
}
