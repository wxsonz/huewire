/* sys/install/install_files.c: paths, reading a file whole, unlinking, and
** pruning empty huewire* folders. sys/install/CONTRACT.md */
#define _XOPEN_SOURCE 700

#include "install_internal.h"
#include "../../core/text/text.h"
#include "../apply/apply.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

bool	install_join(char *out, const char *dir, const char *rel)
{
	int	n;

	if (dir == NULL || dir[0] == '\0' || rel == NULL || rel[0] == '\0')
		return (false);
	n = snprintf(out, PATH_MAX_LEN, "%s/%s", dir, rel);
	return (n > 0 && n < PATH_MAX_LEN);
}

void	install_fail(t_ctx *ctx, t_target t, const char *what,
	const char *path)
{
	if (ctx->log->err.len > 0)
		return ;
	if (path != NULL && path[0] != '\0')
		text_putf(&ctx->log->err, "huewire: %s: %s %s\n",
			apply_target_name(t), what, path);
	else
		text_putf(&ctx->log->err, "huewire: %s: %s\n",
			apply_target_name(t), what);
}

void	install_say(t_ctx *ctx, t_target t, const char *what,
	const char *path)
{
	if (path != NULL && path[0] != '\0')
		text_putf(&ctx->log->out, "%s: %s %s\n",
			apply_target_name(t), what, path);
	else
		text_putf(&ctx->log->out, "%s: %s\n", apply_target_name(t), what);
}

t_err	install_read(const char *path, char *buf, size_t *len, bool *exists)
{
	int			fd;
	struct stat	st;
	ssize_t		n;

	*len = 0;
	*exists = false;
	fd = open(path, O_RDONLY | O_NONBLOCK);
	if (fd < 0 && (errno == ENOENT || errno == ENOTDIR))
		return (ERR_OK);
	if (fd < 0)
		return (ERR_IO);
	if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode))
	{
		close(fd);
		return (ERR_IO);
	}
	n = 1;
	while (n > 0 && *len <= RECORD_ORIG_MAX)
	{
		n = read(fd, buf + *len, RECORD_ORIG_MAX + 1 - *len);
		if (n > 0)
			*len += (size_t)n;
		if (n < 0 && errno == EINTR)
			n = 1;
	}
	close(fd);
	buf[*len] = '\0';
	if (n < 0)
		return (ERR_IO);
	*exists = true;
	return (*len > RECORD_ORIG_MAX ? ERR_NO_SPACE : ERR_OK);
}

/* follow symlinks so dotfiles stay linked; missing paths stay as-is */
void	install_resolve(const char *path, char *out)
{
	char	real[PATH_MAX];

	if (realpath(path, real) != NULL && strlen(real) < PATH_MAX_LEN)
		snprintf(out, PATH_MAX_LEN, "%s", real);
	else
		snprintf(out, PATH_MAX_LEN, "%s", path);
}

t_err	install_unlink(const char *path, bool *was)
{
	*was = false;
	if (unlink(path) == 0)
	{
		*was = true;
		return (ERR_OK);
	}
	if (errno == ENOENT || errno == ENOTDIR)
		return (ERR_OK);
	return (ERR_IO);
}

/* B6: prune empty folders up to highest huewire* under path's base dir */
void	install_prune_huewire(const char *path, const t_ctx *ctx)
{
	char	dir[PATH_MAX_LEN];
	char	*slash;
	char	*p;
	size_t	best;
	t_base	b;

	snprintf(dir, sizeof(dir), "%s", path);
	slash = strrchr(dir, '/');
	if (slash == NULL || slash == dir)
		return ;
	*slash = '\0';
	best = 0;
	for (b = BASE_HOME; b < BASE_COUNT; b++)
	{
		size_t	n;

		n = strlen(ctx->dir[b]);
		if (n > best && strncmp(dir, ctx->dir[b], n) == 0 && dir[n] == '/')
			best = n;
	}
	p = dir + best;
	while (*p != '\0' && !(*p == '/' && strncasecmp(p + 1, "huewire", 7) == 0))
		p++;
	if (*p == '\0')
		return ;
	while (p[1] != '\0' && p[1] != '/')
		p++;
	best = (size_t)(p - dir) + 1;
	while (rmdir(dir) == 0 && strlen(dir) > best)
		*strrchr(dir, '/') = '\0';
}
