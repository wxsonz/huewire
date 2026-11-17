/* tests/sys/state/state_test.h: shared by the sys/state tests (not a test).
** A session, the state file's path, choices, and error names so a stub
** fails with "not built". */
#ifndef STATE_TEST_H
# define STATE_TEST_H

# include "../../lib/hwtest.h"
# include "../../../sys/state/state.h"
# include <fcntl.h>

static inline const char	*st_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

/* the state file's path in the session */
static inline void	st_path(char *out, size_t cap)
{
	snprintf(out, cap, "%s/huewire/state", getenv("XDG_STATE_HOME"));
}

/* the state file holds len bytes of data (its folder made) */
static inline void	st_put(const char *data, size_t len)
{
	char	path[1024];
	int		fd;

	snprintf(path, sizeof(path), "%s/huewire", getenv("XDG_STATE_HOME"));
	mkdir(path, 0755);
	st_path(path, sizeof(path));
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0 || (len > 0 && write(fd, data, len) != (ssize_t)len))
	{
		perror("test setup: state file");
		exit(2);
	}
	close(fd);
}

/* the state file's bytes into buf; returns the length, -1 if no file */
static inline long	st_read(char *buf, size_t cap)
{
	char	path[1024];
	FILE	*f;
	size_t	n;

	st_path(path, sizeof(path));
	f = fopen(path, "rb");
	if (f == NULL)
		return (-1);
	n = fread(buf, 1, cap - 1, f);
	fclose(f);
	buf[n] = '\0';
	return ((long)n);
}

/* a choice of count names (second may be NULL) */
static inline t_choice	st_choice(uint32_t count, const char *a, const char *b)
{
	t_choice	c;

	memset(&c, 0, sizeof(c));
	c.count = count;
	if (a != NULL)
		snprintf(c.name[0], NAME_MAX_LEN, "%s", a);
	if (b != NULL)
		snprintf(c.name[1], NAME_MAX_LEN, "%s", b);
	return (c);
}

/* a choice whose first name is n 'x' bytes */
static inline t_choice	st_long(size_t n)
{
	t_choice	c;

	memset(&c, 0, sizeof(c));
	c.count = 1;
	memset(c.name[0], 'x', n);
	return (c);
}

/* state_load gives want_err, and count 0 when it isn't ERR_OK-with-a-choice;
** returns 1 when the error is as wanted */
static inline int	st_loads(const char *what, t_choice *out, t_err want)
{
	char	msg[2048];
	t_err	err;

	memset(out, 0x55, sizeof(*out));
	err = state_load(out);
	snprintf(msg, sizeof(msg), "%s: state_load got %s, want %s", what,
		st_err(err), st_err(want));
	HW_CHECK(err == want, msg);
	if (err != ERR_OK)
	{
		snprintf(msg, sizeof(msg), "%s: out count is %u after an error",
			what, out->count);
		HW_CHECK(out->count == 0, msg);
	}
	return (err == want);
}

/* load gives exactly the choice want */
static inline void	st_same(const char *what, const t_choice *want)
{
	char		msg[2048];
	t_choice	got;
	uint32_t	i;

	if (!st_loads(what, &got, ERR_OK))
		return ;
	snprintf(msg, sizeof(msg), "%s: count %u, want %u", what, got.count,
		want->count);
	HW_CHECK(got.count == want->count, msg);
	for (i = 0; i < want->count && i < 2 && got.count == want->count; i++)
	{
		snprintf(msg, sizeof(msg), "%s: name %u is \"%s\", want \"%s\"",
			what, i, got.name[i], want->name[i]);
		HW_CHECK(strcmp(got.name[i], want->name[i]) == 0, msg);
	}
}

/* a fresh state folder: HOME and XDG_STATE_HOME as the session made them */
static inline void	st_clear(void)
{
	char	cmd[1100];

	snprintf(cmd, sizeof(cmd), "rm -rf '%s/huewire'",
		getenv("XDG_STATE_HOME"));
	if (system(cmd) != 0)
		exit(2);
}

#endif
