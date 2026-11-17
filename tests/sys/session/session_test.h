/* tests/sys/session/session_test.h: shared helpers for the sys/session
** tests (sys/session/CONTRACT.md). */
#ifndef SESSION_TEST_H
# define SESSION_TEST_H

# include "tests/sys/apply/apply_test.h"
# include "core/text/text.h"
# include "sys/session/session.h"
# include "sys/state/state.h"
# include <dirent.h>
# include <errno.h>
# include <sys/wait.h>

# define ST_ROOT 600
# define ST_PATH 1024
# define ST_FILES_MAX 256

typedef struct s_st_files
{
	char	rel[ST_FILES_MAX][ST_PATH];
	int		count;
}	t_st_files;

static inline void	st_mkdirs(const char *path)
{
	char	buf[ST_PATH];
	size_t	i;

	snprintf(buf, sizeof(buf), "%s", path);
	for (i = 1; buf[i] != '\0'; i++)
	{
		if (buf[i] != '/')
			continue ;
		buf[i] = '\0';
		mkdir(buf, 0755);
		buf[i] = '/';
	}
	mkdir(buf, 0755);
}

static inline const char	*st_hw_themes(void)
{
	const char	*themes;
	DIR			*d;

	themes = getenv("HW_THEMES");
	if (themes == NULL || themes[0] == '\0')
		themes = "/usr/share/ghostty/themes";
	d = opendir(themes);
	if (d == NULL)
		hw_skip("no theme folder (HW_THEMES)");
	closedir(d);
	return (themes);
}

static inline void	st_write_file(const char *path, const char *text)
{
	char	dir[ST_PATH];
	char	*slash;
	FILE	*f;

	snprintf(dir, sizeof(dir), "%s", path);
	slash = strrchr(dir, '/');
	if (slash != NULL)
	{
		*slash = '\0';
		st_mkdirs(dir);
	}
	f = fopen(path, "wb");
	if (f == NULL || fputs(text, f) < 0 || fclose(f) != 0)
	{
		fprintf(stderr, "test setup: cannot write %s: %s\n", path,
			strerror(errno));
		exit(2);
	}
}

static inline void	st_init_root(const char *root)
{
	static const char *const	subs[] = {"home", "config", "data", "state",
		"cache", "runtime", "share/ghostty/themes"};
	char						path[ST_PATH];
	size_t						i;

	for (i = 0; i < sizeof(subs) / sizeof(subs[0]); i++)
	{
		snprintf(path, sizeof(path), "%s/%s", root, subs[i]);
		st_mkdirs(path);
	}
}

static inline void	st_set_env(const char *root, const char *data_dirs)
{
	static const char *const	vars[] = {"HOME", "XDG_CONFIG_HOME",
		"XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME",
		"XDG_RUNTIME_DIR", "HUEWIRE_RECORD"};
	static const char *const	subs[] = {"home", "config", "data",
		"state", "cache", "runtime", "record"};
	char						path[ST_PATH];
	size_t						i;

	for (i = 0; i < sizeof(vars) / sizeof(vars[0]); i++)
	{
		snprintf(path, sizeof(path), "%s/%s", root, subs[i]);
		setenv(vars[i], path, 1);
	}
	setenv("XDG_DATA_DIRS", data_dirs, 1);
	unsetenv("DBUS_SESSION_BUS_ADDRESS");
}

static inline int	st_run_cli(const char *root, const char *data_dirs,
						char *const argv[], char *out_buf, size_t out_cap)
{
	const char	*bin;
	int			pfd[2];
	pid_t		pid;
	int			status;
	size_t		got;
	ssize_t		n;

	bin = getenv("HUEWIRE");
	if (bin == NULL || bin[0] == '\0')
		hw_skip("HUEWIRE not set");
	if (pipe(pfd) != 0)
		exit(2);
	pid = fork();
	if (pid < 0)
		exit(2);
	if (pid == 0)
	{
		close(pfd[0]);
		dup2(pfd[1], STDOUT_FILENO);
		close(pfd[1]);
		st_set_env(root, data_dirs);
		execv(bin, argv);
		_exit(127);
	}
	close(pfd[1]);
	got = 0;
	for (;;)
	{
		char	discard[256];

		if (out_buf != NULL && got + 1 < out_cap)
			n = read(pfd[0], out_buf + got, out_cap - 1 - got);
		else
			n = read(pfd[0], discard, sizeof(discard));
		if (n <= 0)
			break ;
		if (out_buf != NULL && got + 1 < out_cap)
			got += (size_t)n;
	}
	if (out_buf != NULL && out_cap > 0)
		out_buf[got] = '\0';
	close(pfd[0]);
	if (waitpid(pid, &status, 0) < 0 || !WIFEXITED(status))
		return (-1);
	return (WEXITSTATUS(status));
}

static inline void	st_walk(const char *base, const char *rel,
						t_st_files *list)
{
	char			dir_path[PATH_MAX_LEN];
	char			sub[ST_PATH];
	DIR				*d;
	struct dirent	*e;
	struct stat		st;

	if (snprintf(dir_path, sizeof(dir_path), "%s/%s", base, rel)
		>= (int)sizeof(dir_path))
		return ;
	d = opendir(dir_path);
	if (d == NULL)
		return ;
	while ((e = readdir(d)) != NULL)
	{
		if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
			continue ;
		if (snprintf(sub, sizeof(sub), "%s/%s", rel, e->d_name)
			>= (int)sizeof(sub))
			continue ;
		if (snprintf(dir_path, sizeof(dir_path), "%s/%s", base, sub)
			>= (int)sizeof(dir_path))
			continue ;
		if (lstat(dir_path, &st) != 0)
			continue ;
		if (S_ISDIR(st.st_mode))
			st_walk(base, sub, list);
		else if (list->count < ST_FILES_MAX)
		{
			snprintf(list->rel[list->count], ST_PATH, "%s", sub);
			list->count++;
		}
	}
	closedir(d);
}

static inline int	st_str_cmp(const void *a, const void *b)
{
	return (strcmp((const char *)a, (const char *)b));
}

static inline void	st_collect(const char *root, t_st_files *list)
{
	static const char *const	areas[] = {"home", "config", "data",
		"state", "cache"};
	size_t						i;

	list->count = 0;
	for (i = 0; i < sizeof(areas) / sizeof(areas[0]); i++)
		st_walk(root, areas[i], list);
	if (list->count > 0)
		qsort(list->rel, (size_t)list->count, ST_PATH, st_str_cmp);
}

/* replaces every occurrence of needle in in (len bytes) with "<ROOT>" */
static inline char	*st_norm(const char *in, size_t len, const char *needle,
						size_t *out_len)
{
	size_t	nlen;
	size_t	cap;
	char	*buf;
	size_t	i;
	size_t	j;

	nlen = strlen(needle);
	cap = len + 64;
	buf = malloc(cap);
	if (buf == NULL)
		exit(2);
	i = 0;
	j = 0;
	while (i < len)
	{
		if (nlen > 0 && i + nlen <= len && memcmp(in + i, needle, nlen) == 0)
		{
			if (j + 6 + (len - i) >= cap)
			{
				cap = cap * 2 + 64;
				buf = realloc(buf, cap);
			}
			memcpy(buf + j, "<ROOT>", 6);
			j += 6;
			i += nlen;
		}
		else
		{
			if (j + 2 >= cap)
			{
				cap = cap * 2 + 64;
				buf = realloc(buf, cap);
			}
			buf[j++] = in[i++];
		}
	}
	buf[j] = '\0';
	*out_len = j;
	return (buf);
}

static inline void	st_compare_files(const char *path_a, const char *root_a,
						const char *path_b, const char *root_b,
						const char *label)
{
	size_t	la;
	size_t	lb;
	size_t	na;
	size_t	nb;
	char	*ba;
	char	*bb;
	char	*ca;
	char	*cb;

	ba = at_read(path_a, &la);
	bb = at_read(path_b, &lb);
	HW_CHECK(ba != NULL && bb != NULL, label);
	if (ba != NULL && bb != NULL)
	{
		ca = st_norm(ba, la, root_a, &na);
		cb = st_norm(bb, lb, root_b, &nb);
		if (na != nb || memcmp(ca, cb, na) != 0)
		{
			fprintf(stderr, "%s differs: %s vs %s\n", label, path_a, path_b);
			HW_CHECK(0, label);
		}
		free(ca);
		free(cb);
	}
	free(ba);
	free(bb);
}

static inline void	st_compare_trees(const char *root_a, const char *root_b)
{
	t_st_files	fa;
	t_st_files	fb;
	int			i;
	char		pa[PATH_MAX_LEN];
	char		pb[PATH_MAX_LEN];

	st_collect(root_a, &fa);
	st_collect(root_b, &fb);
	HW_CHECK(fa.count == fb.count, "file count differs between session and cli");
	for (i = 0; i < fa.count && i < fb.count; i++)
	{
		HW_CHECK(strcmp(fa.rel[i], fb.rel[i]) == 0, "file list differs");
		if (strcmp(fa.rel[i], fb.rel[i]) != 0)
			continue ;
		snprintf(pa, sizeof(pa), "%s/%s", root_a, fa.rel[i]);
		snprintf(pb, sizeof(pb), "%s/%s", root_b, fb.rel[i]);
		st_compare_files(pa, root_a, pb, root_b, fa.rel[i]);
	}
	snprintf(pa, sizeof(pa), "%s/record", root_a);
	snprintf(pb, sizeof(pb), "%s/record", root_b);
	HW_CHECK(at_exists(pa) == at_exists(pb), "record presence differs");
	if (at_exists(pa) && at_exists(pb))
		st_compare_files(pa, root_a, pb, root_b, "HUEWIRE_RECORD");
}

#endif
