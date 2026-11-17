/* sys/install/install_internal.h: what install's own files share.
** sys/install/CONTRACT.md */
#ifndef INSTALL_INTERNAL_H
# define INSTALL_INTERNAL_H

# include "install.h"
# include "../record/record.h"

/* a config file is read whole: record keeps at most RECORD_ORIG_MAX bytes,
** and the added lines need room beside them */
# define INSTALL_BUF_CAP ((size_t)RECORD_ORIG_MAX + 4096)

/* one run: the config, the base folders, the log, and two scratch buffers
** (a file's bytes, the bytes to leave in it), malloc'd per run */
typedef struct s_ctx
{
	t_config	cfg;
	char		dir[BASE_COUNT][PATH_MAX_LEN];
	char		*buf[2];
	t_apply_log	*log;
}	t_ctx;

/* a place a config file may be: under a base folder */
typedef struct s_cand
{
	t_base		base;
	const char	*rel;
}	t_cand;

/* one app's row (FLOW-4). file: where its own config may be, the first
** that exists wins, none: the first. include: what the app is told to read
** (under the config folder); prefix: the include line's prefix before it. */
typedef struct s_app
{
	t_target	target;
	t_err		(*install)(const struct s_app *app, t_ctx *ctx);
	t_err		(*undo)(const struct s_app *app, t_ctx *ctx,
					const t_record *rec);
	t_cand		file[2];
	const char	*include;
	const char	*prefix;
}	t_app;

/* install_includes.c: tmux, ghostty, mako and fuzzel */
t_err	install_includes(const t_app *app, t_ctx *ctx);
t_err	install_undo_includes(const t_app *app, t_ctx *ctx,
			const t_record *rec);

/* install_files.c */
bool	install_join(char *out, const char *dir, const char *rel);
void	install_fail(t_ctx *ctx, t_target t, const char *what,
			const char *path);
void	install_say(t_ctx *ctx, t_target t, const char *what,
			const char *path);
t_err	install_read(const char *path, char *buf, size_t *len, bool *exists);
void	install_resolve(const char *path, char *out);
t_err	install_unlink(const char *path, bool *was);
void	install_prune_huewire(const char *path, const t_ctx *ctx);

#endif
