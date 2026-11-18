/* tests/sys/marks/marks_test.h: shared by the sys/marks tests (not a test).
** A session, paths, file helpers, and error names. */
#ifndef MARKS_TEST_H
# define MARKS_TEST_H

# include "../../lib/hwtest.h"
# include "../../../sys/marks/marks.h"
# include <fcntl.h>

static inline const char	*mk_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

static inline void	mk_path(char *out, size_t cap)
{
	snprintf(out, cap, "%s/huewire/marks", getenv("XDG_STATE_HOME"));
}

static inline void	mk_put(const char *data, size_t len)
{
	char	path[1024];
	int		fd;

	snprintf(path, sizeof(path), "%s/huewire", getenv("XDG_STATE_HOME"));
	mkdir(path, 0755);
	mk_path(path, sizeof(path));
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0 || (len > 0 && write(fd, data, len) != (ssize_t)len))
	{
		perror("test setup: marks file");
		exit(2);
	}
	close(fd);
}

static inline void	mk_put_ghostty(const char *name, const char *data,
	size_t len)
{
	char	path[1024];
	int		fd;

	snprintf(path, sizeof(path), "%s/ghostty", getenv("XDG_CONFIG_HOME"));
	mkdir(path, 0755);
	snprintf(path, sizeof(path), "%s/ghostty/%s",
		getenv("XDG_CONFIG_HOME"), name);
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0 || (len > 0 && write(fd, data, len) != (ssize_t)len))
	{
		perror("test setup: ghostty config");
		exit(2);
	}
	close(fd);
}

static inline long	mk_read(char *buf, size_t cap)
{
	char	path[1024];
	FILE	*f;
	size_t	n;

	mk_path(path, sizeof(path));
	f = fopen(path, "rb");
	if (f == NULL)
		return (-1);
	n = fread(buf, 1, cap - 1, f);
	fclose(f);
	buf[n] = '\0';
	return ((long)n);
}

static inline void	mk_clear(void)
{
	char	cmd[1100];

	snprintf(cmd, sizeof(cmd), "rm -rf '%s/huewire' '%s/ghostty'",
		getenv("XDG_STATE_HOME"), getenv("XDG_CONFIG_HOME"));
	if (system(cmd) != 0)
		exit(2);
}

static inline int	mk_loads(const char *what, t_marks *out, t_err want)
{
	char	msg[2048];
	t_err	err;

	memset(out, 0x55, sizeof(*out));
	err = marks_load(out);
	snprintf(msg, sizeof(msg), "%s: marks_load got %s, want %s", what,
		mk_err(err), mk_err(want));
	HW_CHECK(err == want, msg);
	if (err != ERR_OK)
	{
		snprintf(msg, sizeof(msg),
			"%s: out counts (%u/%u/%u) non-zero after error",
			what, out->nfav, out->nrecent, out->nhidden);
		HW_CHECK(out->nfav == 0 && out->nrecent == 0 && out->nhidden == 0,
			msg);
	}
	return (err == want);
}

static inline void	mk_same(const char *what, const t_marks *want)
{
	static t_marks	got;
	char			msg[2048];
	uint32_t		i;

	if (!mk_loads(what, &got, ERR_OK))
		return ;
	snprintf(msg, sizeof(msg), "%s: counts %u/%u/%u, want %u/%u/%u", what,
		got.nfav, got.nrecent, got.nhidden,
		want->nfav, want->nrecent, want->nhidden);
	HW_CHECK(got.nfav == want->nfav && got.nrecent == want->nrecent
		&& got.nhidden == want->nhidden, msg);
	for (i = 0; i < want->nfav && i < got.nfav; i++)
	{
		snprintf(msg, sizeof(msg), "%s: fav[%u] is \"%s\", want \"%s\"",
			what, i, got.fav[i], want->fav[i]);
		HW_CHECK(strcmp(got.fav[i], want->fav[i]) == 0, msg);
	}
	for (i = 0; i < want->nrecent && i < got.nrecent; i++)
	{
		snprintf(msg, sizeof(msg), "%s: recent[%u] is \"%s\", want \"%s\"",
			what, i, got.recent[i], want->recent[i]);
		HW_CHECK(strcmp(got.recent[i], want->recent[i]) == 0, msg);
	}
	for (i = 0; i < want->nhidden && i < got.nhidden; i++)
	{
		snprintf(msg, sizeof(msg), "%s: hidden[%u] is \"%s\", want \"%s\"",
			what, i, got.hidden[i], want->hidden[i]);
		HW_CHECK(strcmp(got.hidden[i], want->hidden[i]) == 0, msg);
	}
}

#endif
