/* sys/install/install_internal.h: what install's own files share.
** sys/install/CONTRACT.md */
#ifndef INSTALL_INTERNAL_H
# define INSTALL_INTERNAL_H

# include "install.h"
# include "../record/record.h"

/* a config file is read whole: record keeps at most RECORD_ORIG_MAX bytes,
** and the added lines need room beside them */
# define INSTALL_BUF_CAP ((size_t)RECORD_ORIG_MAX + 4096)

/* one run: the config, the base folders, the log, three scratch buffers
** (a file's bytes, the bytes to leave in it, a step between), malloc'd per
** run, and the current app's missing folders before its install runs */
typedef struct s_ctx
{
	t_config	cfg;
	char		dir[BASE_COUNT][PATH_MAX_LEN];
	char		*buf[3];
	t_apply_log	*log;
	uint32_t	ndir;
	char		dir_miss[RECORD_DIRS_MAX][PATH_MAX_LEN];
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

/* what undoing one recorded file needs: the app, its record, the entry i,
** and how to take huewire's values out of a file that was edited since */
typedef struct s_undo
{
	t_ctx			*ctx;
	const t_app		*app;
	const t_record	*rec;
	uint32_t		i;
	t_err			(*cut)(const struct s_undo *u, const char *in, size_t len,
						t_text *out);
}	t_undo;

/* one file being changed: its place, its bytes (buf[0]), the record, the
** bytes to leave in it (out), and the entry as install first saw it */
typedef struct s_edit
{
	const t_app	*app;
	t_ctx		*ctx;
	t_record	rec;
	char		path[PATH_MAX_LEN];
	char		real[PATH_MAX_LEN];
	size_t		len;
	bool		existed;
	t_text		out;
	uint32_t	nvalue;
	t_record_value	value[RECORD_VALUES_MAX];
}	t_edit;

/* install_edit.c: open a file (buf[0]), note old values, commit new bytes */
t_err	install_edit_open(t_edit *ed, const t_app *app, t_ctx *ctx,
			const char *path);
void	install_edit_old(t_edit *ed, const char *key, const char *old);
t_err	install_edit_commit(t_edit *ed);
bool	install_edit_same(const t_edit *ed);

/* install_settings.c: yazi and claude */
t_err	install_yazi(const t_app *app, t_ctx *ctx);
t_err	install_undo_yazi(const t_app *app, t_ctx *ctx, const t_record *rec);
t_err	install_claude(const t_app *app, t_ctx *ctx);
t_err	install_undo_claude(const t_app *app, t_ctx *ctx, const t_record *rec);

/* install_apps.c: hermes, kde and nvim; install_vesktop.c */
t_err	install_nvim(const t_app *app, t_ctx *ctx);
t_err	install_vesktop(const t_app *app, t_ctx *ctx);
t_err	install_undo_vesktop(const t_app *app, t_ctx *ctx, const t_record *rec);
t_err	install_hermes(const t_app *app, t_ctx *ctx);
t_err	install_undo_hermes(const t_app *app, t_ctx *ctx, const t_record *rec);
t_err	install_kde(const t_app *app, t_ctx *ctx);
t_err	install_undo_kde(const t_app *app, t_ctx *ctx, const t_record *rec);

/* install_spicetify.c */
t_err	install_spicetify(const t_app *app, t_ctx *ctx);
t_err	install_undo_spicetify(const t_app *app, t_ctx *ctx,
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
t_err	install_undo_file(const t_undo *u);
t_err	install_marker(const t_app *app, t_ctx *ctx, const char *say);
t_err	install_ensure_record(const t_app *app, t_ctx *ctx);
void	install_record_dirs(t_record *rec, const t_ctx *ctx);
int		install_find(const t_record *rec, const char *path);
t_err	install_exec(t_ctx *ctx, t_target t, const char *const *argv,
			t_text *out);

#endif
