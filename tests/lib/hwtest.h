/* tests/lib/hwtest.h: helpers for C tests: checks, a temporary session
** (DESK-8), golden files, skips. tests/lib/CONTRACT.md */
#ifndef HWTEST_H
# define HWTEST_H

# define _POSIX_C_SOURCE 200809L
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/stat.h>
# include <unistd.h>

static int	g_hw_failed;
static char	g_hw_session[512];

# define HW_CHECK(cond, msg) hw_check_at((cond), (msg), __FILE__, __LINE__)

static inline void	hw_check_at(int ok, const char *msg, const char *file, int line)
{
	if (ok)
		return ;
	fprintf(stderr, "%s:%d: FAIL: %s\n", file, line, msg);
	g_hw_failed++;
}

static inline void	hw_skip(const char *msg)
{
	printf("skipped: %s\n", msg);
	exit(77);
}

static inline int	hw_done(void)
{
	if (g_hw_failed)
		fprintf(stderr, "%d check(s) failed\n", g_hw_failed);
	return (g_hw_failed != 0);
}

static inline void	hw_session_end(void)
{
	char	cmd[600];

	if (g_hw_session[0] == '\0')
		return ;
	snprintf(cmd, sizeof(cmd), "rm -rf '%s'", g_hw_session);
	if (system(cmd) != 0)
		fprintf(stderr, "hwtest: could not remove %s\n", g_hw_session);
	g_hw_session[0] = '\0';
}

static inline void	hw_session_dir(const char *var, const char *sub, mode_t mode)
{
	char	path[600];

	snprintf(path, sizeof(path), "%s/%s", g_hw_session, sub);
	mkdir(path, mode);
	setenv(var, path, 1);
}

/* HOME and every XDG_* in a new folder, removed at exit */
static inline void	hw_session_begin(void)
{
	const char	*tmp;

	tmp = getenv("TMPDIR");
	if (tmp == NULL || tmp[0] == '\0')
		tmp = "/tmp";
	snprintf(g_hw_session, sizeof(g_hw_session), "%s/hwtest.XXXXXX", tmp);
	if (mkdtemp(g_hw_session) == NULL)
	{
		perror("hwtest: mkdtemp");
		exit(2);
	}
	atexit(hw_session_end);
	hw_session_dir("HOME", "home", 0755);
	hw_session_dir("XDG_CONFIG_HOME", "config", 0755);
	hw_session_dir("XDG_DATA_HOME", "data", 0755);
	hw_session_dir("XDG_STATE_HOME", "state", 0755);
	hw_session_dir("XDG_CACHE_HOME", "cache", 0755);
	hw_session_dir("XDG_RUNTIME_DIR", "runtime", 0700);
	setenv("XDG_DATA_DIRS", "/usr/share", 1);
	hw_session_dir("HUEWIRE_RECORD", "record", 0755);
	rmdir(getenv("HUEWIRE_RECORD"));
	unsetenv("DBUS_SESSION_BUS_ADDRESS");
}

/* 1 when data equals the file's bytes; else prints the first differing
** line of each and returns 0 */
static inline int	hw_golden(const char *path, const char *data, size_t len)
{
	FILE	*f;
	char	*want;
	long	n;
	size_t	i;
	size_t	line;

	f = fopen(path, "rb");
	if (f == NULL)
	{
		fprintf(stderr, "hwtest: no golden file %s\n", path);
		return (0);
	}
	fseek(f, 0, SEEK_END);
	n = ftell(f);
	rewind(f);
	want = malloc((size_t)n + 1);
	if (want == NULL || fread(want, 1, (size_t)n, f) != (size_t)n)
	{
		fclose(f);
		free(want);
		return (0);
	}
	fclose(f);
	line = 1;
	for (i = 0; i < len && i < (size_t)n && data[i] == want[i]; i++)
		line += (data[i] == '\n');
	if (i == len && i == (size_t)n)
	{
		free(want);
		return (1);
	}
	fprintf(stderr, "%s: differs at line %zu, byte %zu\n", path, line, i);
	free(want);
	return (0);
}

#endif
