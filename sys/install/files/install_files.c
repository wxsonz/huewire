/* sys/install/install_files.c: paths, reading a file whole, unlinking, and
** pruning empty huewire* folders. sys/install/CONTRACT.md */
#define _XOPEN_SOURCE 700

#include "../install_internal.h"
#include "../../../core/text/text.h"
#include "../../apply/apply.h"
#include "../../exec/exec.h"
#include "../../files/files.h"
#include "../../../core/sha256/sha256.h"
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

/* the entry of rec for path, or -1 */
int	install_find(const t_record *rec, const char *path)
{
	uint32_t	i;

	for (i = 0; i < rec->count; i++)
		if (strcmp(rec->entry[i].path, path) == 0)
			return ((int)i);
	return (-1);
}

/* an app with nothing to change: one record entry with no file, so uninstall
** knows it; the second run says already installed */
t_err	install_marker(const t_app *app, t_ctx *ctx, const char *say)
{
	const char	*name;
	t_record	rec;
	t_err		e;

	name = apply_target_name(app->target);
	e = record_load(name, &rec);
	if (e != ERR_OK)
	{
		install_fail(ctx, app->target, "cannot read record", "");
		return (e);
	}
	if (rec.count > 0)
	{
		install_say(ctx, app->target, "already installed", "");
		return (ERR_OK);
	}
	memset(&rec, 0, sizeof(rec));
	rec.count = 1;
	install_record_dirs(&rec, ctx);
	e = record_save(name, &rec);
	if (e != ERR_OK)
		install_fail(ctx, app->target, "cannot save record", "");
	else
		install_say(ctx, app->target, say, "");
	return (e);
}

/* runs argv (out: its stdout kept, else dropped); a missing tool or a
** failure is told in log->err and returned */
t_err	install_exec(t_ctx *ctx, t_target t, const char *const *argv,
	t_text *out)
{
	char	what[PATH_MAX_LEN];
	int		status;
	t_err	e;

	status = 0;
	e = out != NULL ? exec_read(argv, out, &status) : exec_run(argv, &status);
	if (e == ERR_NOT_FOUND)
	{
		snprintf(what, sizeof(what), "%s not found", argv[0]);
		install_fail(ctx, t, what, "");
		return (e);
	}
	if (e == ERR_OK && status != 0)
		e = ERR_IO;
	if (e != ERR_OK)
	{
		snprintf(what, sizeof(what), "%s failed (exit %d)", argv[0], status);
		install_fail(ctx, t, what, "");
	}
	return (e);
}

/* put one recorded file back: still as install left it, its original bytes
** (or gone); edited since, u->cut takes huewire's values out of it */
t_err	install_undo_file(const t_undo *u)
{
	const t_record_entry	*en;
	const char				*name;
	t_ctx					*ctx;
	char					real[PATH_MAX_LEN];
	char					hex[65];
	t_text					out;
	size_t					len;
	bool					existed;
	bool					changed;
	t_err					e;

	ctx = u->ctx;
	en = &u->rec->entry[u->i];
	name = apply_target_name(u->app->target);
	install_resolve(en->path, real);
	e = install_read(real, ctx->buf[0], &len, &existed);
	if (e != ERR_OK || !existed)
		return (e);
	sha256_hex(ctx->buf[0], len, hex);
	out = text_init(ctx->buf[1], INSTALL_BUF_CAP);
	if (en->wrote[0] != '\0' && strcmp(hex, en->wrote) == 0 && !en->existed)
	{
		e = install_unlink(real, &changed);
		if (e == ERR_OK && changed)
			install_say(ctx, u->app->target, "removed", en->path);
		return (e);
	}
	if (en->wrote[0] != '\0' && strcmp(hex, en->wrote) == 0 && en->has_orig)
	{
		e = record_original(name, u->i, &out);
		if (e == ERR_OK)
			e = files_write(real, out.data, out.len, &changed);
		if (e == ERR_OK)
			install_say(ctx, u->app->target, "restored", en->path);
		return (e);
	}
	e = u->cut(u, ctx->buf[0], len, &out);
	if (e == ERR_OK)
		e = files_write(real, out.data, out.len, &changed);
	if (e == ERR_OK)
		text_putf(&ctx->log->out, "%s: %s changed since install: took out "
			"huewire's lines only\n", name, en->path);
	return (e);
}

/* copy the missing folders collected before this app's install into a new
** record */
void	install_record_dirs(t_record *rec, const t_ctx *ctx)
{
	uint32_t	i;

	rec->ndir = ctx->ndir;
	for (i = 0; i < ctx->ndir; i++)
		snprintf(rec->dir[i], PATH_MAX_LEN, "%s", ctx->dir_miss[i]);
}

/* an app that installed with nothing to record (a setting that was already
** right, a line left to the user) still gets a marker, so uninstall puts
** its generated files away */
t_err	install_ensure_record(const t_app *app, t_ctx *ctx)
{
	const char	*name;
	t_record	rec;
	t_err		e;

	name = apply_target_name(app->target);
	e = record_load(name, &rec);
	if (e == ERR_OK && rec.count == 0)
	{
		memset(&rec, 0, sizeof(rec));
		rec.count = 1;
		install_record_dirs(&rec, ctx);
		e = record_save(name, &rec);
	}
	if (e != ERR_OK)
		install_fail(ctx, app->target, "cannot save record", "");
	return (e);
}
