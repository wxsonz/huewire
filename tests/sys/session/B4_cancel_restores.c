/* B4: after previews of other themes, cancel writes the start choice's
** live and settled files back byte for byte; a saved pair too; and when
** nothing is saved, ERR_OK with "nothing saved to go back to". */
#include "session_test.h"

typedef struct s_snap
{
	char	*ghostty;
	size_t	ghostty_len;
	char	*tmux;
	size_t	tmux_len;
	char	*mako;
	size_t	mako_len;
	char	*nvim;
	size_t	nvim_len;
	char	*hermes;
	size_t	hermes_len;
	char	*yazi;
	size_t	yazi_len;
	char	*state;
	size_t	state_len;
}	t_snap;

static void	snap_take(const char *root, t_snap *sn)
{
	char	p[ST_PATH];

	snprintf(p, sizeof(p), "%s/config/ghostty/huewire.conf", root);
	sn->ghostty = at_read(p, &sn->ghostty_len);
	snprintf(p, sizeof(p), "%s/config/tmux/huewire.conf", root);
	sn->tmux = at_read(p, &sn->tmux_len);
	snprintf(p, sizeof(p), "%s/config/mako/huewire", root);
	sn->mako = at_read(p, &sn->mako_len);
	snprintf(p, sizeof(p), "%s/config/nvim/lua/huewire_palette.lua", root);
	sn->nvim = at_read(p, &sn->nvim_len);
	snprintf(p, sizeof(p), "%s/home/.hermes/skins/default.yaml", root);
	sn->hermes = at_read(p, &sn->hermes_len);
	snprintf(p, sizeof(p), "%s/config/yazi/flavors/huewire.yazi/flavor.toml",
		root);
	sn->yazi = at_read(p, &sn->yazi_len);
	snprintf(p, sizeof(p), "%s/state/huewire/state", root);
	sn->state = at_read(p, &sn->state_len);
	HW_CHECK(sn->ghostty && sn->tmux && sn->mako && sn->nvim
		&& sn->hermes && sn->yazi && sn->state, "snap_take all files exist");
}

static void	snap_free(t_snap *sn)
{
	free(sn->ghostty);
	free(sn->tmux);
	free(sn->mako);
	free(sn->nvim);
	free(sn->hermes);
	free(sn->yazi);
	free(sn->state);
}

static int	bytes_eq(const char *a, size_t la, const char *b, size_t lb)
{
	return (a != NULL && b != NULL && la == lb && memcmp(a, b, la) == 0);
}

static void	snap_check(const char *root, const t_snap *want, const char *tag)
{
	t_snap	now;

	snap_take(root, &now);
	HW_CHECK(bytes_eq(now.ghostty, now.ghostty_len, want->ghostty,
			want->ghostty_len), tag);
	HW_CHECK(bytes_eq(now.tmux, now.tmux_len, want->tmux, want->tmux_len), tag);
	HW_CHECK(bytes_eq(now.mako, now.mako_len, want->mako, want->mako_len), tag);
	HW_CHECK(bytes_eq(now.nvim, now.nvim_len, want->nvim, want->nvim_len), tag);
	HW_CHECK(bytes_eq(now.hermes, now.hermes_len, want->hermes,
			want->hermes_len), tag);
	HW_CHECK(bytes_eq(now.yazi, now.yazi_len, want->yazi, want->yazi_len), tag);
	HW_CHECK(bytes_eq(now.state, now.state_len, want->state, want->state_len),
		tag);
	snap_free(&now);
}

static void	snap_changed(const char *root, const t_snap *old, const char *tag)
{
	t_snap	now;

	snap_take(root, &now);
	HW_CHECK(!bytes_eq(now.ghostty, now.ghostty_len, old->ghostty,
			old->ghostty_len), tag);
	HW_CHECK(!bytes_eq(now.tmux, now.tmux_len, old->tmux, old->tmux_len), tag);
	HW_CHECK(!bytes_eq(now.hermes, now.hermes_len, old->hermes,
			old->hermes_len), tag);
	HW_CHECK(bytes_eq(now.yazi, now.yazi_len, old->yazi, old->yazi_len),
		"preview did not touch TIER_ALL yazi");
	HW_CHECK(bytes_eq(now.state, now.state_len, old->state, old->state_len),
		"preview did not touch state");
	snap_free(&now);
}

static void	setup_root(const char *root)
{
	char	p[ST_PATH];

	st_init_root(root);
	snprintf(p, sizeof(p), "%s/share/ghostty/themes/start-dark", root);
	st_write_file(p,
		"background = #101216\nforeground = #e0e4e8\npalette = 4=#3878c8\n");
	snprintf(p, sizeof(p), "%s/share/ghostty/themes/start-light", root);
	st_write_file(p,
		"background = #f5f2eb\nforeground = #242424\npalette = 4=#2050a0\n");
	snprintf(p, sizeof(p), "%s/share/ghostty/themes/other-one", root);
	st_write_file(p,
		"background = #2a1820\nforeground = #f0dce4\npalette = 1=#d04868\n");
	snprintf(p, sizeof(p), "%s/home/.hermes/skins/default.yaml", root);
	st_write_file(p, "name: default\n");
	snprintf(p, sizeof(p), "%s/config/huewire/config.toml", root);
	st_write_file(p,
		"targets = [\"ghostty\", \"tmux\", \"mako\", \"nvim\", "
		"\"hermes\", \"yazi\"]\n"
		"[[hermes_skins]]\n"
		"home = \"~/.hermes\"\n"
		"skin = \"default\"\n");
}

int	main(void)
{
	char		root[ST_ROOT];
	char		dirs[ST_PATH];
	t_session	s;
	t_tlog		t;
	t_snap		sn;
	uint32_t	other;
	char		*argv[7];

	hw_session_begin();
	snprintf(root, sizeof(root), "%s/s", g_hw_session);
	setup_root(root);
	snprintf(dirs, sizeof(dirs), "%s/share", root);
	st_set_env(root, dirs);

	/* 1. nothing saved: cancel returns ERR_OK with its message */
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open with no state");
	other = browse_find(&s.browse, "other-one");
	HW_CHECK(other < s.browse.count, "other-one found");
	at_log_init(&t);
	HW_CHECK(session_preview(&s, other, TIER_LIVE, &t.log) == ERR_OK,
		"preview with no state");
	at_log_init(&t);
	HW_CHECK(session_cancel(&s, &t.log) == ERR_OK, "cancel with no state");
	HW_CHECK(strstr(t.out, "nothing saved to go back to") != NULL,
		"cancel message when nothing saved");
	session_close(&s);

	/* 2. single saved theme: preview settled, then cancel restores all */
	argv[0] = getenv("HUEWIRE");
	argv[1] = "set";
	argv[2] = "start-dark";
	argv[3] = NULL;
	HW_CHECK(st_run_cli(root, dirs, argv, NULL, 0) == 0, "set start-dark");
	snap_take(root, &sn);
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open single");
	other = browse_find(&s.browse, "other-one");
	at_log_init(&t);
	HW_CHECK(session_preview(&s, other, TIER_SETTLED, &t.log) == ERR_OK,
		"preview other-one settled");
	snap_changed(root, &sn, "preview changed live and settled files");
	at_log_init(&t);
	HW_CHECK(session_cancel(&s, &t.log) == ERR_OK, "cancel single");
	snap_check(root, &sn, "cancel restored single live and settled files");
	snap_free(&sn);
	session_close(&s);

	/* 3. saved pair: preview settled, then cancel restores pair byte for byte */
	argv[1] = "set";
	argv[2] = "--light";
	argv[3] = "start-light";
	argv[4] = "--dark";
	argv[5] = "start-dark";
	argv[6] = NULL;
	HW_CHECK(st_run_cli(root, dirs, argv, NULL, 0) == 0, "set pair");
	snap_take(root, &sn);
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open pair");
	other = browse_find(&s.browse, "other-one");
	at_log_init(&t);
	HW_CHECK(session_preview(&s, other, TIER_SETTLED, &t.log) == ERR_OK,
		"preview over pair settled");
	snap_changed(root, &sn, "preview over pair changed files");
	at_log_init(&t);
	HW_CHECK(session_cancel(&s, &t.log) == ERR_OK, "cancel pair");
	snap_check(root, &sn, "cancel restored pair live and settled files");
	snap_free(&sn);
	session_close(&s);
	return (hw_done());
}
