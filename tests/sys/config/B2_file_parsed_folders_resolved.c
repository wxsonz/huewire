/* B2: a file: what config_parse gives, folders resolved; exists true only
** for folders that are there. sys/config/CONTRACT.md */
#include "config_test.h"

typedef struct s_want
{
	char		dir[PATH_MAX_LEN];
	t_accent	colour;
	bool		exists;
}	t_want;

static void	check_account(const t_config *c, uint32_t i, const t_want *w)
{
	char	msg[128];

	if (i >= c->naccounts)
		return ;
	if (strcmp(c->account[i].dir, w->dir) != 0)
		fprintf(stderr, "account %u: dir '%.300s', want '%.300s'\n",
			i, c->account[i].dir, w->dir);
	snprintf(msg, sizeof(msg), "account %u: dir resolved", i);
	HW_CHECK(strcmp(c->account[i].dir, w->dir) == 0, msg);
	snprintf(msg, sizeof(msg), "account %u: colour as written", i);
	HW_CHECK(c->account[i].colour == w->colour, msg);
	snprintf(msg, sizeof(msg), "account %u: exists is %s", i,
		w->exists ? "true" : "false");
	HW_CHECK(c->account[i].exists == w->exists, msg);
}

static t_err	load(t_config *c)
{
	t_text	err;
	t_err	r;

	err = ct_reset(c);
	r = config_load(c, &err);
	if (r != ERR_OK)
		fprintf(stderr, "config_load returned %d (err: %s)\n", (int)r,
			g_err_buf);
	return (r);
}

/* eight accounts (ACCOUNTS_MAX), each kind of folder */
static void	full_list(void)
{
	char		p[PATH_MAX_LEN];
	char		q[PATH_MAX_LEN];
	char		text[8192];
	t_want		w[8];
	t_config	c;
	uint32_t	i;

	ct_home(p, sizeof(p), ".claude");
	mkdir(p, 0755);
	ct_home(p, sizeof(p), "real");
	mkdir(p, 0755);
	ct_home(q, sizeof(q), "work");
	symlink(p, q);
	ct_home(p, sizeof(p), "afile");
	fclose(fopen(p, "w"));
	ct_home(p, sizeof(p), "nowhere");
	ct_home(q, sizeof(q), "dangling");
	symlink(p, q);
	snprintf(text, sizeof(text),
		"# a test config\n"
		"accent = \"magenta\"\n"
		"kde_side = \"light\"\n"
		"claude_side = \"light\"\n"
		"claude_accounts = { \"~/.claude\" = \"red\", \"~/work\" = \"green\","
		" \"~/gone\" = \"yellow\", \"~/afile\" = \"cyan\", \"~\" = \"blue\","
		" \"%s\" = \"magenta\", \"~other/x\" = \"red\","
		" \"~/dangling\" = \"green\" }\n",
		ct_env("XDG_DATA_HOME"));
	ct_write_config_str(text);
	ct_home(w[0].dir, PATH_MAX_LEN, ".claude");
	w[0].colour = ACCENT_RED;
	w[0].exists = true;
	ct_home(w[1].dir, PATH_MAX_LEN, "work");
	w[1].colour = ACCENT_GREEN;
	w[1].exists = true;
	ct_home(w[2].dir, PATH_MAX_LEN, "gone");
	w[2].colour = ACCENT_YELLOW;
	w[2].exists = false;
	ct_home(w[3].dir, PATH_MAX_LEN, "afile");
	w[3].colour = ACCENT_CYAN;
	w[3].exists = false;
	ct_home(w[4].dir, PATH_MAX_LEN, "");
	w[4].colour = ACCENT_BLUE;
	w[4].exists = true;
	snprintf(w[5].dir, PATH_MAX_LEN, "%s", ct_env("XDG_DATA_HOME"));
	w[5].colour = ACCENT_MAGENTA;
	w[5].exists = true;
	snprintf(w[6].dir, PATH_MAX_LEN, "~other/x");
	w[6].colour = ACCENT_RED;
	w[6].exists = false;
	ct_home(w[7].dir, PATH_MAX_LEN, "dangling");
	w[7].colour = ACCENT_GREEN;
	w[7].exists = false;
	HW_CHECK(load(&c) == ERR_OK, "full list: ERR_OK");
	HW_CHECK(c.accent == ACCENT_MAGENTA, "full list: accent magenta");
	HW_CHECK(c.kde_side == SIDE_LIGHT, "full list: kde_side light");
	HW_CHECK(c.claude_side == SIDE_LIGHT, "full list: claude_side light");
	HW_CHECK(c.naccounts == 8, "full list: eight accounts, in order");
	for (i = 0; i < 8; i++)
		check_account(&c, i, &w[i]);
}

/* no claude_accounts: the default account, wearing the accent */
static void	accent_only(void)
{
	t_config	c;
	t_want		w;

	ct_write_config_str("accent = \"red\"  # comment\n");
	ct_home(w.dir, PATH_MAX_LEN, ".claude");
	w.colour = ACCENT_RED;
	w.exists = true;
	HW_CHECK(load(&c) == ERR_OK, "accent only: ERR_OK");
	HW_CHECK(c.accent == ACCENT_RED, "accent only: accent red");
	HW_CHECK(c.kde_side == SIDE_DARK, "accent only: kde_side dark");
	HW_CHECK(c.claude_side == SIDE_DARK, "accent only: claude_side dark");
	HW_CHECK(c.naccounts == 1, "accent only: one account");
	check_account(&c, 0, &w);
}

/* claude_accounts = {}: no account */
static void	no_accounts(void)
{
	t_config	c;

	ct_write_config_str("claude_accounts = {}\n");
	HW_CHECK(load(&c) == ERR_OK, "{}: ERR_OK");
	HW_CHECK(c.naccounts == 0, "{}: no account");
	HW_CHECK(c.accent == ACCENT_BLUE, "{}: accent blue");
}

/* an empty file: the defaults, resolved */
static void	empty_file(void)
{
	t_config	c;
	t_want		w;

	ct_write_config("", 0);
	ct_home(w.dir, PATH_MAX_LEN, ".claude");
	w.colour = ACCENT_BLUE;
	w.exists = true;
	HW_CHECK(load(&c) == ERR_OK, "empty file: ERR_OK");
	ct_check_default_settings(&c);
	check_account(&c, 0, &w);
}

int	main(void)
{
	hw_session_begin();
	full_list();
	accent_only();
	no_accounts();
	empty_file();
	return (hw_done());
}
