/* B7: every run, any tier, writes <cache>/huewire/scheme.json =
** scheme_cache_json(s, digest), digest = first 16 hex of
** sha256_hex(scheme_json(s)), via files_write (only when bytes change),
** even when a target fails; a write error is the run's error only if no
** other came first. */
#include "recolour_test.h"
#include "core/scheme/scheme.h"
#include "core/sha256/sha256.h"
#include "core/text/text.h"
#include "sys/library/library.h"
#include <sys/wait.h>

#define B7_JSON_CAP 131072

/* writes a Ghostty theme file to $XDG_DATA_HOME/huewire/themes/<name> */
static void	write_theme(const char *name, const char *body)
{
	char	dir[PATH_MAX_LEN];
	char	path[PATH_MAX_LEN + 256];
	FILE	*f;

	snprintf(dir, sizeof(dir), "%s/huewire", getenv("XDG_DATA_HOME"));
	mkdir(dir, 0755);
	snprintf(dir, sizeof(dir), "%s/huewire/themes", getenv("XDG_DATA_HOME"));
	mkdir(dir, 0755);
	snprintf(path, sizeof(path), "%s/huewire/themes/%s",
		getenv("XDG_DATA_HOME"), name);
	f = fopen(path, "w");
	HW_CHECK(f != NULL, "test setup: could not write theme");
	if (f != NULL)
	{
		fputs(body, f);
		fclose(f);
	}
}

/* runs `$HUEWIRE dump <theme> --accent <accent>` and strips its trailing '\n';
** caller frees the returned buffer */
static char	*run_dump(const char *theme, const char *accent, size_t *len)
{
	int		pfd[2];
	pid_t	pid;
	char	*buf;
	size_t	used;
	ssize_t	n;
	int		status;

	*len = 0;
	if (pipe(pfd) != 0)
		return (NULL);
	pid = fork();
	if (pid == 0)
	{
		char	*argv[6];

		close(pfd[0]);
		dup2(pfd[1], STDOUT_FILENO);
		close(pfd[1]);
		argv[0] = getenv("HUEWIRE");
		argv[1] = "dump";
		argv[2] = (char *)theme;
		argv[3] = "--accent";
		argv[4] = (char *)accent;
		argv[5] = NULL;
		execv(argv[0], argv);
		_exit(127);
	}
	close(pfd[1]);
	buf = malloc(B7_JSON_CAP);
	used = 0;
	while (buf != NULL && used + 1 < B7_JSON_CAP)
	{
		n = read(pfd[0], buf + used, B7_JSON_CAP - 1 - used);
		if (n <= 0)
			break ;
		used += (size_t)n;
	}
	close(pfd[0]);
	status = 0;
	waitpid(pid, &status, 0);
	HW_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0,
		"huewire dump did not exit 0");
	if (buf == NULL)
		return (NULL);
	if (used > 0 && buf[used - 1] == '\n')
		used--;
	buf[used] = '\0';
	*len = used;
	return (buf);
}

/* builds one scheme by loading theme from the library with accent */
static void	build_one(const char *theme, t_accent accent, t_scheme *out)
{
	t_raw	raw;

	HW_CHECK(library_load(theme, &raw) == ERR_OK, "library_load failed");
	HW_CHECK(scheme_build(&raw, accent, out) == ERR_OK, "scheme_build failed");
}

static void	check_cache_equals(const char *want, size_t wlen, const char *msg)
{
	char	path[PATH_MAX_LEN];
	char	*got;
	size_t	glen;

	snprintf(path, sizeof(path), "%s/huewire/scheme.json",
		getenv("XDG_CACHE_HOME"));
	got = at_read(path, &glen);
	HW_CHECK(got != NULL && glen == wlen && memcmp(got, want, wlen) == 0,
		msg);
	free(got);
}

/* renders scheme_cache_json(s, digest) where digest is first 16 hex of
** sha256_hex over sorted (or over scheme_json(s) when sorted is NULL) */
static void	build_cache_want(const t_schemes *s, const char *sorted,
	size_t slen, t_text *out)
{
	char	hex[65];
	char	digest[17];

	if (sorted == NULL)
	{
		scheme_json(s, out);
		HW_CHECK(!out->full, "scheme_json set full");
		sha256_hex(out->data, out->len, hex);
		*out = text_init(out->data, out->cap);
	}
	else
		sha256_hex(sorted, slen, hex);
	memcpy(digest, hex, 16);
	digest[16] = '\0';
	scheme_cache_json(s, digest, out);
	HW_CHECK(!out->full, "scheme_cache_json set full");
}

static void	test_single_pair_and_mtime(void)
{
	t_schemes	s;
	t_tlog		t;
	char		cache_path[PATH_MAX_LEN];
	struct stat	st;
	ino_t		ino;
	char		*dump_single;
	char		*dump_light;
	char		*dump_dark;
	size_t		dlen;
	size_t		llen;
	size_t		rlen;
	char		*pair_want;
	char		*json_buf;
	t_text		jt;

	hw_session_begin();
	at_write_config("accent = \"green\"\ntargets = [\"tmux\"]\n");
	write_theme("b7-dark",
		"background = #1a1b26\nforeground = #c0caf5\npalette = 2=#9ece6a\n");
	write_theme("b7-light",
		"background = #f5f5f5\nforeground = #202020\npalette = 2=#2f7f3f\n");

	/* 1. single theme at TIER_LIVE: equals scheme_cache_json from dump */
	memset(&s, 0, sizeof(s));
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	build_one("b7-dark", ACCENT_GREEN, &s.scheme[0]);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_LIVE, &s, &t.log) == ERR_OK,
		"single TIER_LIVE failed");
	dump_single = run_dump("b7-dark", "green", &dlen);
	json_buf = malloc(B7_JSON_CAP);
	HW_CHECK(dump_single != NULL && dlen > 0 && json_buf != NULL,
		"dump single empty");
	jt = text_init(json_buf, B7_JSON_CAP);
	build_cache_want(&s, dump_single, dlen, &jt);
	check_cache_equals(jt.data, jt.len,
		"single scheme.json differs from scheme_cache_json");
	free(dump_single);

	/* 2. second run leaves mtime and inode untouched, and prints nothing new */
	snprintf(cache_path, sizeof(cache_path), "%s/huewire/scheme.json",
		getenv("XDG_CACHE_HOME"));
	HW_CHECK(stat(cache_path, &st) == 0, "stat scheme.json");
	ino = st.st_ino;
	at_age(cache_path);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_LIVE, &s, &t.log) == ERR_OK,
		"second run failed");
	HW_CHECK(at_untouched(cache_path, ino),
		"second run rewrote scheme.json (mtime/inode changed)");
	HW_CHECK(at_same(t.out, "tmux: up to date\n", "second run out"),
		"second run out changed");

	/* 3. pair at TIER_ALL: digest over {"dark": ..., "light": ...} */
	memset(&s, 0, sizeof(s));
	s.count = 2;
	s.side[0] = SIDE_LIGHT;
	s.side[1] = SIDE_DARK;
	build_one("b7-light", ACCENT_GREEN, &s.scheme[0]);
	build_one("b7-dark", ACCENT_GREEN, &s.scheme[1]);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_OK,
		"pair TIER_ALL failed");

	dump_dark = run_dump("b7-dark", "green", &dlen);
	dump_light = run_dump("b7-light", "green", &llen);
	HW_CHECK(dump_dark != NULL && dump_light != NULL, "dump pair failed");
	/* strip `{"single": ` (11 bytes) and `}` (1 byte) from each dump */
	HW_CHECK(dlen > 12 && strncmp(dump_dark, "{\"single\": ", 11) == 0,
		"unexpected dump dark prefix");
	HW_CHECK(llen > 12 && strncmp(dump_light, "{\"single\": ", 11) == 0,
		"unexpected dump light prefix");
	pair_want = malloc(B7_JSON_CAP);
	HW_CHECK(pair_want != NULL, "oom");
	rlen = (size_t)snprintf(pair_want, B7_JSON_CAP,
		"{\"dark\": %.*s, \"light\": %.*s}",
		(int)(dlen - 12), dump_dark + 11,
		(int)(llen - 12), dump_light + 11);
	jt = text_init(json_buf, B7_JSON_CAP);
	scheme_json(&s, &jt);
	HW_CHECK(!jt.full && jt.len == rlen
		&& memcmp(json_buf, pair_want, rlen) == 0,
		"scheme_json mismatch");
	jt = text_init(json_buf, B7_JSON_CAP);
	build_cache_want(&s, pair_want, rlen, &jt);
	check_cache_equals(jt.data, jt.len,
		"pair scheme.json differs from scheme_cache_json");
	free(pair_want);
	free(json_buf);
	free(dump_dark);
	free(dump_light);
	hw_session_end();
}

static void	test_errors_and_target_failure(void)
{
	t_schemes	s1;
	t_schemes	s2;
	t_tlog		t;
	char		tmux_dir[PATH_MAX_LEN];
	char		cache_dir[PATH_MAX_LEN];
	char		*want;
	char		*buf;
	t_text		jt;

	if (geteuid() == 0)
		hw_skip("root writes into read-only folders");
	hw_session_begin();
	at_write_config("targets = [\"tmux\"]\n");
	s1 = at_single(21);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_SETTLED, &s1, &t.log) == ERR_OK,
		"initial SETTLED run failed");

	/* 1. target fails: scheme.json is STILL written with new scheme */
	rt_cpath(tmux_dir, sizeof(tmux_dir), "tmux");
	chmod(tmux_dir, 0555);
	s2 = at_single(22);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_SETTLED, &s2, &t.log) == ERR_IO,
		"target write failure should return ERR_IO");
	HW_CHECK(strncmp(t.err, "huewire: tmux:", 14) == 0,
		"err should name tmux");
	buf = malloc(B7_JSON_CAP);
	HW_CHECK(buf != NULL, "oom");
	jt = text_init(buf, B7_JSON_CAP);
	build_cache_want(&s2, NULL, 0, &jt);
	check_cache_equals(jt.data, jt.len,
		"scheme.json was not updated when target failed");
	free(buf);
	chmod(tmux_dir, 0755);

	/* 2. cache write fails alone: returns write error and names scheme.json */
	snprintf(cache_dir, sizeof(cache_dir), "%s/huewire",
		getenv("XDG_CACHE_HOME"));
	chmod(cache_dir, 0555);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_LIVE, &s1, &t.log) == ERR_IO,
		"cache write failure should return ERR_IO");
	HW_CHECK(strstr(t.err, "scheme.json") != NULL && at_one_line(&t.log.err),
		"err should be one line naming scheme.json");

	/* 3. both target and cache fail: target's first error wins */
	chmod(tmux_dir, 0555);
	want = "huewire: tmux:";
	s2 = at_single(23);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_LIVE, &s2, &t.log) == ERR_IO,
		"combined failure should return ERR_IO");
	HW_CHECK(strncmp(t.err, want, strlen(want)) == 0
		&& at_one_line(&t.log.err),
		"err should keep tmux's first error line");
	chmod(tmux_dir, 0755);
	chmod(cache_dir, 0755);
	hw_session_end();
}

int	main(void)
{
	test_single_pair_and_mtime();
	test_errors_and_target_failure();
	return (hw_done());
}
