/* B8: when HUEWIRE_RECORD is unset or empty, each selected target runs
** in its own forked child all at once; logs and first error are appended
** in config order (byte-for-byte the recorded-order shape), and two
** 0.3s LIVE reloads finish under 0.5 s. */
#include "recolour_test.h"

static double	now_ms(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6);
}

/* finds the real `sleep` binary in PATH before PATH is replaced by bin */
static void	find_sleep(char *out, size_t cap)
{
	const char	*path;
	const char	*p;
	const char	*colon;
	size_t		len;

	path = getenv("PATH");
	if (path != NULL)
	{
		p = path;
		while (*p != '\0')
		{
			colon = strchr(p, ':');
			len = colon != NULL ? (size_t)(colon - p) : strlen(p);
			if (len > 0 && len + 7 < cap)
			{
				snprintf(out, cap, "%.*s/sleep", (int)len, p);
				if (access(out, X_OK) == 0)
					return ;
			}
			if (colon == NULL)
				break ;
			p = colon + 1;
		}
	}
	snprintf(out, cap, "/bin/sleep");
}

static void	make_tool(const char *bin, const char *tool,
				const char *sleep_cmd, const char *sleep_s, int code)
{
	char	script[700];
	char	ran[700];
	FILE	*f;

	snprintf(script, sizeof(script), "%s/%s", bin, tool);
	snprintf(ran, sizeof(ran), "%s/%s-ran", g_hw_session, tool);
	f = fopen(script, "w");
	if (f == NULL)
		hw_skip("test setup: could not write fake tool");
	fprintf(f,
		"#!/bin/sh\n'%s' %s\nprintf '%%s\\n' \"$*\" >> '%s'\nexit %d\n",
		sleep_cmd, sleep_s, ran, code);
	fclose(f);
	chmod(script, 0755);
}

static void	clear_written(void)
{
	char	path[PATH_MAX_LEN];

	at_path(path, sizeof(path), "huewire.conf");
	unlink(path);
	at_gpath(path, sizeof(path), "huewire.conf");
	unlink(path);
	snprintf(path, sizeof(path), "%s/huewire/scheme.json",
		getenv("XDG_CACHE_HOME"));
	unlink(path);
}

static void	test_parallel_timing_and_parity(const char *orig_path,
				const char *sleep_cmd)
{
	char		bin[600];
	char		rec[600];
	char		ran_tmux[700];
	char		ran_gdbus[700];
	char		path[PATH_MAX_LEN];
	t_schemes	s;
	t_tlog		t_par;
	t_tlog		t_empty;
	t_tlog		t_rec;
	double		start;
	double		elapsed;
	t_err		e;

	hw_session_begin();
	snprintf(rec, sizeof(rec), "%s", getenv("HUEWIRE_RECORD"));
	at_write_config("targets = [\"tmux\", \"ghostty\", \"yazi\"]\n");
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	mkdir(bin, 0755);
	make_tool(bin, "tmux", sleep_cmd, "0.3", 0);
	make_tool(bin, "gdbus", sleep_cmd, "0.3", 0);
	setenv("PATH", bin, 1);

	/* 1. HUEWIRE_RECORD unset: two 0.3s LIVE targets take under 0.5 s */
	unsetenv("HUEWIRE_RECORD");
	s = at_single(17);
	at_log_init(&t_par);
	start = now_ms();
	e = recolour_run(TIER_LIVE, &s, &t_par.log);
	elapsed = now_ms() - start;
	printf("parallel two 0.3s targets: %.1f ms (limit 500)\n", elapsed);
	HW_CHECK(e == ERR_OK, "parallel LIVE not ERR_OK");
	HW_CHECK(t_par.err[0] == '\0' && !t_par.log.reload_failed,
		"parallel LIVE had err or reload_failed");
	HW_CHECK(elapsed < 500.0, "parallel LIVE took >= 500 ms");
	HW_CHECK(elapsed >= 250.0, "fake reload tools did not sleep 0.3s");
	snprintf(ran_tmux, sizeof(ran_tmux), "%s/tmux-ran", g_hw_session);
	snprintf(ran_gdbus, sizeof(ran_gdbus), "%s/gdbus-ran", g_hw_session);
	HW_CHECK(at_exists(ran_tmux), "fake tmux did not run");
	HW_CHECK(at_exists(ran_gdbus), "fake gdbus did not run");
	HW_CHECK(rt_lines(t_par.out, "yazi") == 0, "LIVE ran yazi");
	snprintf(path, sizeof(path), "%s/huewire/scheme.json",
		getenv("XDG_CACHE_HOME"));
	HW_CHECK(at_exists(path), "parent did not write scheme.json");

	/* 2. exact byte-for-byte parity with one-by-one recorded run */
	clear_written();
	setenv("HUEWIRE_RECORD", rec, 1);
	at_log_init(&t_rec);
	HW_CHECK(recolour_run(TIER_LIVE, &s, &t_rec.log) == ERR_OK,
		"recorded LIVE failed");
	HW_CHECK(at_same(t_par.out, t_rec.out, "parallel vs recorded out"),
		"parallel out differs from recorded-order out");
	HW_CHECK(at_same(t_par.err, t_rec.err, "parallel vs recorded err"),
		"parallel err differs from recorded-order err");

	/* 3. HUEWIRE_RECORD="" (empty) also runs in parallel */
	clear_written();
	unlink(ran_tmux);
	unlink(ran_gdbus);
	setenv("HUEWIRE_RECORD", "", 1);
	at_log_init(&t_empty);
	start = now_ms();
	e = recolour_run(TIER_LIVE, &s, &t_empty.log);
	elapsed = now_ms() - start;
	printf("empty HUEWIRE_RECORD two 0.3s targets: %.1f ms (limit 500)\n",
		elapsed);
	HW_CHECK(e == ERR_OK, "empty-record parallel LIVE failed");
	HW_CHECK(elapsed < 500.0, "empty-record parallel took >= 500 ms");
	HW_CHECK(at_exists(ran_tmux) && at_exists(ran_gdbus),
		"empty-record did not run both tools");
	HW_CHECK(at_same(t_empty.out, t_rec.out, "empty-record out"),
		"empty-record out differs from recorded-order out");
	setenv("PATH", orig_path, 1);
	hw_session_end();
}

static void	test_config_order_when_second_finishes_first(const char *orig_path,
				const char *sleep_cmd)
{
	char		bin[600];
	char		tmux_wrote[PATH_MAX_LEN + 32];
	char		ghostty_wrote[PATH_MAX_LEN + 32];
	char		p[PATH_MAX_LEN];
	t_schemes	s;
	t_tlog		t;
	const char	*a;
	const char	*b;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"ghostty\"]\n");
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	mkdir(bin, 0755);
	make_tool(bin, "tmux", sleep_cmd, "0.3", 2);
	make_tool(bin, "gdbus", sleep_cmd, "0.05", 3);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
	s = at_single(19);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_LIVE, &s, &t.log) == ERR_OK,
		"reload failures should return ERR_OK");
	HW_CHECK(t.log.reload_failed, "reload_failed should be true");
	at_path(p, sizeof(p), "huewire.conf");
	snprintf(tmux_wrote, sizeof(tmux_wrote), "tmux: wrote %s\n", p);
	at_gpath(p, sizeof(p), "huewire.conf");
	snprintf(ghostty_wrote, sizeof(ghostty_wrote), "ghostty: wrote %s\n", p);
	a = strstr(t.out, tmux_wrote);
	b = strstr(t.out, ghostty_wrote);
	HW_CHECK(a != NULL && b != NULL && a < b,
		"out is not in config order (tmux before ghostty)");
	HW_CHECK(strncmp(t.err, "huewire: tmux: ", 15) == 0
		&& strstr(t.err, "failed (exit 2)") != NULL,
		"err did not keep tmux's first error in config order");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	setenv("PATH", orig_path, 1);
	hw_session_end();
}

static void	test_write_failure_parallel_others_and_cache_run(
				const char *orig_path, const char *sleep_cmd)
{
	char		bin[600];
	char		dir[PATH_MAX_LEN];
	char		cache_file[PATH_MAX_LEN];
	t_schemes	s;
	t_tlog		t;
	t_err		e;

	if (geteuid() == 0)
		hw_skip("root writes into read-only folders");
	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"ghostty\"]\n");
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	mkdir(bin, 0755);
	make_tool(bin, "gdbus", sleep_cmd, "0.05", 0);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
	rt_cpath(dir, sizeof(dir), "tmux");
	mkdir(dir, 0755);
	chmod(dir, 0555);
	s = at_single(20);
	at_log_init(&t);
	e = recolour_run(TIER_LIVE, &s, &t.log);
	chmod(dir, 0755);
	HW_CHECK(e == ERR_IO, "parallel write error did not return ERR_IO");
	HW_CHECK(strncmp(t.err, "huewire: tmux:", 14) == 0,
		"err does not name tmux");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(rt_lines(t.out, "ghostty: wrote ") == 1,
		"ghostty did not write when tmux failed");
	HW_CHECK(rt_lines(t.out, "ghostty: ran ") == 1,
		"ghostty did not reload when tmux failed");
	snprintf(cache_file, sizeof(cache_file), "%s/huewire/scheme.json",
		getenv("XDG_CACHE_HOME"));
	HW_CHECK(at_exists(cache_file),
		"scheme.json was not written after parallel failure");
	setenv("PATH", orig_path, 1);
	hw_session_end();
}

int	main(void)
{
	char	orig_path[4096];
	char	sleep_cmd[PATH_MAX_LEN];
	const char	*p;

	p = getenv("PATH");
	snprintf(orig_path, sizeof(orig_path), "%s", p != NULL ? p : "");
	find_sleep(sleep_cmd, sizeof(sleep_cmd));
	test_parallel_timing_and_parity(orig_path, sleep_cmd);
	test_config_order_when_second_finishes_first(orig_path, sleep_cmd);
	test_write_failure_parallel_others_and_cache_run(orig_path, sleep_cmd);
	return (hw_done());
}
