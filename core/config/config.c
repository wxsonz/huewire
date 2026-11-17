/* core/config/config.c: the values core/toml reads, mapped to the keys of a
** t_config. core/config/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "config.h"
#include "../scheme/scheme.h"
#include "../text/text.h"
#include "../toml/toml.h"

static const char	ACCENT_WHAT[] = "needs an accent name: red, green, "
	"yellow, blue, magenta or cyan";
static const char	SIDE_WHAT[] = "must be \"light\" or \"dark\"";
static const char	BOOL_WHAT[] = "must be true or false";
static const char	ACCOUNTS_WHAT[] = "must be a { \"dir\" = \"accent\" } "
	"table";

/* what the callback keeps between values. in_accounts: the value being
** read is the top-level claude_accounts table, so its entries are
** accounts. */
typedef struct s_ctx
{
	t_config	*out;
	t_text		*err;
	bool		in_accounts;
	bool		accounts_set;
}	t_ctx;

void	config_defaults(t_config *out)
{
	memset(out, 0, sizeof(*out));
	out->accent = ACCENT_BLUE;
	out->kde_side = SIDE_DARK;
	out->claude_side = SIDE_DARK;
	out->nvim_tier1 = true;
	out->naccounts = 1;
	strcpy(out->account[0].dir, "~/.claude");
	out->account[0].colour = ACCENT_BLUE;
}

/* a known key with a wrong value: config.toml:<line>: "<key>" <what> */
static t_err	fail_key(const t_ctx *c, uint32_t line, const char *key,
			const char *what)
{
	text_putf(c->err, "config.toml:%u: ", line);
	text_put_json(c->err, key);
	text_putf(c->err, " %s", what);
	return (ERR_BAD_INPUT);
}

/* a string value naming an accent; key is the name the error gives */
static t_err	read_accent(const t_ctx *c, const t_toml_item *item,
			const char *key, t_accent *out)
{
	if (item->kind != TOML_STRING || !scheme_accent(item->str, out))
		return (fail_key(c, item->line, key, ACCENT_WHAT));
	return (ERR_OK);
}

/* kde_side and claude_side: "light" or "dark" */
static t_err	read_side(const t_ctx *c, const t_toml_item *item,
			t_side *out)
{
	if (item->kind == TOML_STRING && strcmp(item->str, "light") == 0)
		*out = SIDE_LIGHT;
	else if (item->kind == TOML_STRING && strcmp(item->str, "dark") == 0)
		*out = SIDE_DARK;
	else
		return (fail_key(c, item->line, item->key, SIDE_WHAT));
	return (ERR_OK);
}

/* nvim_tier1: true or false */
static t_err	read_bool(const t_ctx *c, const t_toml_item *item,
			bool *out)
{
	if (item->kind != TOML_BOOL)
		return (fail_key(c, item->line, item->key, BOOL_WHAT));
	*out = item->boolean;
	return (ERR_OK);
}

/* claude_accounts itself: an inline table that replaces the default
** account; {} leaves no account */
static t_err	start_accounts(t_ctx *c, const t_toml_item *item)
{
	if (item->kind != TOML_TABLE)
		return (fail_key(c, item->line, item->key, ACCOUNTS_WHAT));
	memset(c->out->account, 0, sizeof(c->out->account));
	c->out->naccounts = 0;
	c->in_accounts = true;
	c->accounts_set = true;
	return (ERR_OK);
}

/* one entry of claude_accounts: a dir and the accent its mascot wears */
static t_err	add_account(const t_ctx *c, const t_toml_item *item)
{
	t_config	*cfg;
	t_account	*acc;

	cfg = c->out;
	if (cfg->naccounts >= ACCOUNTS_MAX)
	{
		text_putf(c->err, "config.toml:%u: \"claude_accounts\" has more "
			"than %d accounts", item->line, ACCOUNTS_MAX);
		return (ERR_BAD_INPUT);
	}
	acc = &cfg->account[cfg->naccounts];
	assert(strlen(item->key) < sizeof(acc->dir) && "toml key too long");
	strcpy(acc->dir, item->key);
	cfg->naccounts++;
	return (read_accent(c, item, "claude_accounts", &acc->colour));
}

/* a value at the top level: a known key is taken, any other is ignored */
static t_err	read_top(t_ctx *c, const t_toml_item *item)
{
	c->in_accounts = false;
	if (strcmp(item->key, "accent") == 0)
		return (read_accent(c, item, item->key, &c->out->accent));
	if (strcmp(item->key, "kde_side") == 0)
		return (read_side(c, item, &c->out->kde_side));
	if (strcmp(item->key, "claude_side") == 0)
		return (read_side(c, item, &c->out->claude_side));
	if (strcmp(item->key, "nvim_tier1") == 0)
		return (read_bool(c, item, &c->out->nvim_tier1));
	if (strcmp(item->key, "claude_accounts") == 0)
		return (start_accounts(c, item));
	return (ERR_OK);
}

/* core/toml calls this once for every value, in text order */
static t_err	on_item(void *ctx, const t_toml_item *item)
{
	t_ctx	*c;

	/* 1. nothing under a table header counts */
	c = ctx;
	if (item->table[0] != '\0')
		return (ERR_OK);
	/* 2. a top-level statement */
	if (item->parent == NULL)
		return (read_top(c, item));
	/* 3. an entry of claude_accounts; any other inline table's is ignored */
	if (c->in_accounts && strcmp(item->parent, "claude_accounts") == 0)
		return (add_account(c, item));
	return (ERR_OK);
}

t_err	config_parse(const char *text, size_t len, t_config *out, t_text *err)
{
	t_ctx		ctx;
	t_toml_cb	cb;
	t_err		e;

	/* 1. the defaults, then every value the text sets */
	config_defaults(out);
	ctx = (t_ctx){.out = out, .err = err};
	cb = (t_toml_cb){.fn = on_item, .ctx = &ctx};
	e = toml_read(text, len, &cb, err);
	/* 2. a bad text sets nothing */
	if (e != ERR_OK)
	{
		config_defaults(out);
		return (e);
	}
	/* 3. the default account follows the accent */
	if (!ctx.accounts_set)
		out->account[0].colour = out->accent;
	return (ERR_OK);
}
