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
static const char	STR_WHAT[] = "must be a string";
static const char	LONG_WHAT[] = "is too long";
static const char	ARRAY_WHAT[] = "must be an array of strings";
static const char	ACCOUNTS_WHAT[] = "must be a { \"dir\" = \"accent\" } "
	"table";

/* what the callback keeps between values. in_accounts: the value being
** read is the top-level claude_accounts table; in_keep: the array being
** read is hermes_keep or [[hermes_skins]].keep; in_targets: the array
** being read is targets; skin_header: header line of the open
** [[hermes_skins]] element (0 if none). text, len, pos, pos_line: the
** text and a cursor at the start of line pos_line, to tell [[table]] from
** [table] (core/toml does not); seen, seen_array: the last header asked
** about and its answer. */
typedef struct s_ctx
{
	t_config	*out;
	t_text		*err;
	bool		in_accounts;
	bool		accounts_set;
	bool		in_keep;
	bool		in_targets;
	uint32_t	skin_header;
	const char	*text;
	size_t		len;
	size_t		pos;
	uint32_t	pos_line;
	uint32_t	seen;
	bool		seen_array;
	bool		skin_has_home;
	bool		skin_has_skin;
}	t_ctx;

void	config_defaults(t_config *out)
{
	memset(out, 0, sizeof(*out));
	out->accent = ACCENT_BLUE;
	out->kde_side = SIDE_DARK;
	out->claude_side = SIDE_DARK;
	out->nvim_tier1 = true;
	out->kde_panel_shadow = true;
	out->ntargets = 4;
	strcpy(out->target[0], "ghostty");
	strcpy(out->target[1], "tmux");
	strcpy(out->target[2], "yazi");
	strcpy(out->target[3], "nvim");
	out->naccounts = 1;
	strcpy(out->account[0].dir, "~/.claude");
	out->account[0].colour = ACCENT_BLUE;
	out->nskins = 1;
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

/* nvim_tier1, kde_panel_shadow, kde_wallpaper: true or false */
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

/* a string value that fits in dst[cap] (including its NUL) */
static t_err	copy_str(const t_ctx *c, const t_toml_item *item, char *dst,
			size_t cap)
{
	size_t	len;

	if (item->kind != TOML_STRING)
		return (fail_key(c, item->line, item->key, STR_WHAT));
	len = strlen(item->str);
	if (len >= cap)
		return (fail_key(c, item->line, item->key, LONG_WHAT));
	memcpy(dst, item->str, len + 1);
	return (ERR_OK);
}

/* hermes_keep or [[hermes_skins]].keep: an array of up to HERMES_KEEP_MAX
** strings of at most HERMES_KEY_LEN - 1 bytes each */
static t_err	read_keep(t_ctx *c, const t_toml_item *item,
			t_hermes_skin *skin)
{
	if (!c->in_keep)
	{
		if (item->kind != TOML_ARRAY)
			return (fail_key(c, item->line, item->key, ARRAY_WHAT));
		c->in_keep = true;
		return (ERR_OK);
	}
	if (item->kind != TOML_STRING)
		return (fail_key(c, item->line, item->key, ARRAY_WHAT));
	if (skin->nkeep >= HERMES_KEEP_MAX)
	{
		text_putf(c->err, "config.toml:%u: ", item->line);
		text_put_json(c->err, item->key);
		text_putf(c->err, " has more than %d keys", HERMES_KEEP_MAX);
		return (ERR_BAD_INPUT);
	}
	if (copy_str(c, item, skin->keep[skin->nkeep], HERMES_KEY_LEN) != ERR_OK)
		return (ERR_BAD_INPUT);
	skin->nkeep++;
	return (ERR_OK);
}

/* targets: an array of up to TARGETS_MAX strings of at most
** TARGET_NAME_LEN - 1 bytes each, replacing the defaults */
static t_err	read_targets(t_ctx *c, const t_toml_item *item)
{
	t_config	*cfg;

	cfg = c->out;
	if (!c->in_targets)
	{
		if (item->kind != TOML_ARRAY)
			return (fail_key(c, item->line, item->key, ARRAY_WHAT));
		memset(cfg->target, 0, sizeof(cfg->target));
		cfg->ntargets = 0;
		c->in_targets = true;
		return (ERR_OK);
	}
	if (item->kind != TOML_STRING)
		return (fail_key(c, item->line, item->key, ARRAY_WHAT));
	if (cfg->ntargets >= TARGETS_MAX)
	{
		text_putf(c->err, "config.toml:%u: \"targets\" has more than "
			"%d targets", item->line, TARGETS_MAX);
		return (ERR_BAD_INPUT);
	}
	if (copy_str(c, item, cfg->target[cfg->ntargets],
			TARGET_NAME_LEN) != ERR_OK)
		return (ERR_BAD_INPUT);
	cfg->ntargets++;
	return (ERR_OK);
}

/* check the open [[hermes_skins]] element has both home and skin */
static t_err	finish_skin(t_ctx *c)
{
	const t_hermes_skin	*s;

	if (c->skin_header == 0)
		return (ERR_OK);
	s = &c->out->skin[c->out->nskins - 1];
	if (!c->skin_has_home || s->home[0] == '\0')
	{
		text_putf(c->err, "config.toml:%u: \"hermes_skins\" element "
			"needs \"home\"", c->skin_header);
		return (ERR_BAD_INPUT);
	}
	if (!c->skin_has_skin || s->skin[0] == '\0')
	{
		text_putf(c->err, "config.toml:%u: \"hermes_skins\" element "
			"needs \"skin\"", c->skin_header);
		return (ERR_BAD_INPUT);
	}
	c->skin_header = 0;
	c->in_keep = false;
	return (ERR_OK);
}

/* close the previous [[hermes_skins]] element and open a new one */
static t_err	start_skin(t_ctx *c, const t_toml_item *item)
{
	t_err	e;

	e = finish_skin(c);
	if (e != ERR_OK)
		return (e);
	if (c->out->nskins >= HERMES_SKINS_MAX)
	{
		text_putf(c->err, "config.toml:%u: \"hermes_skins\" has more "
			"than %d skins", item->header, HERMES_SKINS_MAX);
		return (ERR_BAD_INPUT);
	}
	c->out->nskins++;
	c->skin_header = item->header;
	c->skin_has_home = false;
	c->skin_has_skin = false;
	c->in_keep = false;
	return (ERR_OK);
}

/* a value inside a [[hermes_skins]] element */
static t_err	read_skin(t_ctx *c, const t_toml_item *item)
{
	t_hermes_skin	*skin;
	t_err			e;

	if (item->header != c->skin_header)
	{
		e = start_skin(c, item);
		if (e != ERR_OK)
			return (e);
	}
	if (item->parent != NULL)
		return (ERR_OK);
	skin = &c->out->skin[c->out->nskins - 1];
	if (c->in_keep && strcmp(item->key, "keep") == 0)
		return (read_keep(c, item, skin));
	c->in_keep = false;
	if (strcmp(item->key, "home") == 0)
	{
		c->skin_has_home = true;
		return (copy_str(c, item, skin->home, PATH_MAX_LEN));
	}
	if (strcmp(item->key, "skin") == 0)
	{
		c->skin_has_skin = true;
		return (copy_str(c, item, skin->skin, NAME_MAX_LEN));
	}
	if (strcmp(item->key, "keep") == 0)
		return (read_keep(c, item, skin));
	return (ERR_OK);
}

/* a value at the top level: a known key is taken, any other is ignored */
static t_err	read_top(t_ctx *c, const t_toml_item *item)
{
	c->in_accounts = false;
	if (c->in_keep && strcmp(item->key, "hermes_keep") == 0)
		return (read_keep(c, item, &c->out->skin[0]));
	c->in_keep = false;
	if (c->in_targets && strcmp(item->key, "targets") == 0)
		return (read_targets(c, item));
	c->in_targets = false;
	if (strcmp(item->key, "accent") == 0)
		return (read_accent(c, item, item->key, &c->out->accent));
	if (strcmp(item->key, "kde_side") == 0)
		return (read_side(c, item, &c->out->kde_side));
	if (strcmp(item->key, "claude_side") == 0)
		return (read_side(c, item, &c->out->claude_side));
	if (strcmp(item->key, "nvim_tier1") == 0)
		return (read_bool(c, item, &c->out->nvim_tier1));
	if (strcmp(item->key, "kde_panel_shadow") == 0)
		return (read_bool(c, item, &c->out->kde_panel_shadow));
	if (strcmp(item->key, "kde_wallpaper") == 0)
		return (read_bool(c, item, &c->out->kde_wallpaper));
	if (strcmp(item->key, "targets") == 0)
		return (read_targets(c, item));
	if (strcmp(item->key, "claude_accounts") == 0)
		return (start_accounts(c, item));
	if (strcmp(item->key, "hermes_home") == 0)
		return (copy_str(c, item, c->out->skin[0].home, PATH_MAX_LEN));
	if (strcmp(item->key, "hermes_skin") == 0)
		return (copy_str(c, item, c->out->skin[0].skin, NAME_MAX_LEN));
	if (strcmp(item->key, "hermes_keep") == 0)
		return (read_keep(c, item, &c->out->skin[0]));
	if (strcmp(item->key, "hermes_light_theme") == 0)
		return (copy_str(c, item, c->out->hermes_light_theme,
				NAME_MAX_LEN));
	if (strcmp(item->key, "hermes_dark_theme") == 0)
		return (copy_str(c, item, c->out->hermes_dark_theme,
				NAME_MAX_LEN));
	return (ERR_OK);
}

/* 1 when the header on line `line` is [[...]]. Headers come in text order,
** so the cursor only moves forward: one pass over the text in all. */
static bool	header_is_array(t_ctx *c, uint32_t line)
{
	const char	*nl;

	if (line == c->seen)
		return (c->seen_array);
	while (c->pos_line < line)
	{
		nl = memchr(c->text + c->pos, '\n', c->len - c->pos);
		assert(nl != NULL);
		c->pos = (size_t)(nl - c->text) + 1;
		c->pos_line++;
	}
	while (c->pos < c->len
		&& (c->text[c->pos] == ' ' || c->text[c->pos] == '\t'))
		c->pos++;
	assert(c->pos + 1 < c->len && c->text[c->pos] == '[');
	c->seen = line;
	c->seen_array = (c->text[c->pos + 1] == '[');
	return (c->seen_array);
}

/* core/toml calls this once for every value, in text order */
static t_err	on_item(void *ctx, const t_toml_item *item)
{
	t_ctx	*c;

	c = ctx;
	/* 1. a [[hermes_skins]] element (a [hermes_skins] table is not one) */
	if (strcmp(item->table, "hermes_skins") == 0
		&& header_is_array(c, item->header))
	{
		c->in_accounts = false;
		c->in_targets = false;
		return (read_skin(c, item));
	}
	/* 2. nothing under any other table header counts */
	if (item->table[0] != '\0')
	{
		c->in_accounts = false;
		c->in_keep = false;
		c->in_targets = false;
		return (finish_skin(c));
	}
	/* 3. a top-level statement */
	if (item->parent == NULL)
		return (read_top(c, item));
	/* 4. an entry of claude_accounts; any other inline table's is ignored */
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
	ctx = (t_ctx){.out = out, .err = err, .text = text, .len = len,
		.pos_line = 1};
	cb = (t_toml_cb){.fn = on_item, .ctx = &ctx};
	e = toml_read(text, len, &cb, err);
	if (e == ERR_OK)
		e = finish_skin(&ctx);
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
