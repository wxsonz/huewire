/* tests/sys/files/files_test.h: shared by the sys/files tests (not a
** test). A session, a scratch folder in it, files made for the tests,
** byte comparisons, and error names so a stub fails with "not built". */
#ifndef FILES_TEST_H
# define FILES_TEST_H

# include "../../lib/hwtest.h"
# include "../../../sys/files/files.h"
# include <dirent.h>
# include <errno.h>
# include <fcntl.h>

# define FT_PATH 1024

static char	g_ft_dir[FT_PATH];

static inline const char	*ft_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

static inline void	ft_die(const char *what, const char *path)
{
	fprintf(stderr, "test setup: %s %s: %s\n", what, path, strerror(errno));
	exit(2);
}

/* a session (hwtest.h) and an empty folder "w" inside it */
static inline void	ft_session(void)
{
	hw_session_begin();
	snprintf(g_ft_dir, sizeof(g_ft_dir), "%s/w", g_hw_session);
	if (mkdir(g_ft_dir, 0755) != 0)
		ft_die("mkdir", g_ft_dir);
}

/* out = g_ft_dir "/" rel */
static inline void	ft_in(char *out, size_t cap, const char *rel)
{
	if (snprintf(out, cap, "%s/%s", g_ft_dir, rel) >= (int)cap)
	{
		fprintf(stderr, "test setup: path too long\n");
		exit(2);
	}
}

/* out = base "/" rel */
static inline void	ft_join(char *out, size_t cap, const char *base,
	const char *rel)
{
	if (snprintf(out, cap, "%s/%s", base, rel) >= (int)cap)
	{
		fprintf(stderr, "test setup: path too long\n");
		exit(2);
	}
}

/* a file at path holding len bytes of data, with mode */
static inline void	ft_put(const char *path, const char *data, size_t len,
	mode_t mode)
{
	int	fd;

	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	if (fd < 0)
		ft_die("open", path);
	if (len > 0 && write(fd, data, len) != (ssize_t)len)
		ft_die("write", path);
	if (fchmod(fd, mode) != 0 || close(fd) != 0)
		ft_die("chmod/close", path);
}

/* 1 when path is a regular file holding exactly len bytes of data */
static inline int	ft_holds(const char *path, const char *data, size_t len)
{
	struct stat	st;
	char		*buf;
	int			fd;
	int			ok;

	if (lstat(path, &st) != 0 || !S_ISREG(st.st_mode)
		|| (size_t)st.st_size != len)
		return (0);
	fd = open(path, O_RDONLY);
	if (fd < 0)
		return (0);
	buf = malloc(len + 1);
	ok = buf != NULL && read(fd, buf, len + 1) == (ssize_t)len
		&& memcmp(buf, data, len) == 0;
	free(buf);
	close(fd);
	return (ok);
}

/* how many entries of folder dir have "huewire-tmp" in their name
** (-1 when dir can't be read) */
static inline int	ft_tmps(const char *dir)
{
	DIR				*d;
	struct dirent	*e;
	int				n;

	d = opendir(dir);
	if (d == NULL)
		return (-1);
	n = 0;
	while ((e = readdir(d)) != NULL)
		n += (strstr(e->d_name, "huewire-tmp") != NULL);
	closedir(d);
	return (n);
}

/* how many entries folder dir holds besides . and .. (-1: can't read) */
static inline int	ft_entries(const char *dir)
{
	DIR				*d;
	struct dirent	*e;
	int				n;

	d = opendir(dir);
	if (d == NULL)
		return (-1);
	n = 0;
	while ((e = readdir(d)) != NULL)
		n += (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0);
	closedir(d);
	return (n);
}

/* files_write(path, data, len) gives want_err (and *changed == want_changed
** when want_err is ERR_OK, or false after an error); returns 1 when both
** are as wanted */
static inline int	ft_write(const char *what, const char *path,
	const char *data, size_t len, t_err want_err, bool want_changed)
{
	char	msg[FT_PATH + 256];
	bool	changed;
	t_err	err;

	if (want_err != ERR_OK)
		want_changed = false;
	changed = !want_changed;
	err = files_write(path, data, len, &changed);
	snprintf(msg, sizeof(msg), "%s: files_write(\"%s\") got %s, want %s",
		what, path, ft_err(err), ft_err(want_err));
	HW_CHECK(err == want_err, msg);
	if (err != want_err)
		return (0);
	snprintf(msg, sizeof(msg), "%s: *changed is %s, want %s", what,
		changed ? "true" : "false", want_changed ? "true" : "false");
	HW_CHECK(changed == want_changed, msg);
	return (changed == want_changed);
}

#endif
