/* sys/recolour/recolour.c: applies schemes to the config's targets, tier
** by tier. sys/recolour/CONTRACT.md */
#include "recolour.h"
#include "../../core/scheme/scheme.h"
#include "../../core/sha256/sha256.h"
#include "../../core/text/text.h"
#include "../config/sysconfig.h"
#include "../files/files.h"
#include "../paths/paths.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define RECOLOUR_OUT_CAP ((size_t)16384)
#define RECOLOUR_ERR_CAP ((size_t)4096)
/* room for a pair's scheme_cache_json even with worst-case escaping */
#define RECOLOUR_JSON_CAP ((size_t)131072)
#define RECOLOUR_DIGEST_LEN ((size_t)16)

/* each target's tier (FLOW-4; BRIEF.md "Live preview") */
static const t_tier	TIERS[TARGET_COUNT] = {
	[TARGET_TMUX] = TIER_LIVE,
	[TARGET_GHOSTTY] = TIER_LIVE,
	[TARGET_MAKO] = TIER_LIVE,
	[TARGET_FUZZEL] = TIER_ALL,
	[TARGET_YAZI] = TIER_ALL,
	[TARGET_CLAUDE] = TIER_LIVE,
	[TARGET_NVIM] = TIER_LIVE,
	[TARGET_HERMES] = TIER_SETTLED,
	[TARGET_SPICETIFY] = TIER_ALL,
	[TARGET_KDE] = TIER_SETTLED,
};

t_tier	recolour_tier_of(t_target t)
{
	return (TIERS[t]);
}

/* the config names to apply: the index of each name's first use, in
** order (B3: a name twice is once). False, and err says why, at the first
** name that is no target. */
static bool	names_check(const t_config *cfg, uint32_t *idx, uint32_t *n,
	t_text *err)
{
	bool		seen[TARGET_COUNT];
	t_target	t;
	uint32_t	i;

	memset(seen, 0, sizeof(seen));
	*n = 0;
	for (i = 0; i < cfg->ntargets; i++)
	{
		if (!apply_target_named(cfg->target[i], &t))
		{
			text_putf(err, "huewire: config: unknown target '%s'\n",
				cfg->target[i]);
			return (false);
		}
		if (seen[t])
			continue ;
		seen[t] = true;
		idx[(*n)++] = i;
	}
	return (true);
}

/* every out line of one target's run, behind "<name>: " */
static void	out_copy(const char *name, const t_text *from, t_text *to)
{
	const char	*p;
	const char	*nl;

	p = from->data;
	while (*p != '\0')
	{
		nl = strchr(p, '\n');
		text_putf(to, "%s: ", name);
		if (nl == NULL)
		{
			text_putf(to, "%s\n", p);
			return ;
		}
		text_putn(to, p, (size_t)(nl - p) + 1);
		p = nl + 1;
	}
}

/* the first line of a target's err, kept when the log has none yet */
static void	err_copy(const t_text *from, t_text *to)
{
	const char	*nl;

	if (from->len == 0 || to->len > 0)
		return ;
	nl = strchr(from->data, '\n');
	if (nl == NULL)
	{
		text_putf(to, "%s\n", from->data);
		return ;
	}
	text_putn(to, from->data, (size_t)(nl - from->data) + 1);
}

/* one run: what to apply, where the result goes, and the log each target
** gets (its buffers are malloc'd and freed here) */
typedef struct s_run
{
	const t_config	*cfg;
	const t_schemes	*s;
	t_tier			upto;
	uint32_t		idx[TARGETS_MAX];
	uint32_t		n;
	t_apply_log		*log;
	t_apply_log		sub;
}	t_run;

/* one name's target, in a log of its own, folded into the run's log */
static t_err	one_target(const char *name, t_run *r)
{
	t_target	t;
	t_err		e;

	apply_target_named(name, &t);
	r->sub.out = text_init(r->sub.out.data, r->sub.out.cap);
	r->sub.err = text_init(r->sub.err.data, r->sub.err.cap);
	r->sub.reload_failed = false;
	e = apply_run(t, r->s, &r->sub);
	out_copy(name, &r->sub.out, &r->log->out);
	err_copy(&r->sub.err, &r->log->err);
	r->log->reload_failed = r->log->reload_failed || r->sub.reload_failed;
	return (e);
}

/* each name up to the tier; the first error is the result */
static t_err	names_run(t_run *r)
{
	t_err		first;
	t_err		e;
	t_target	t;
	uint32_t	i;

	first = ERR_OK;
	for (i = 0; i < r->n; i++)
	{
		apply_target_named(r->cfg->target[r->idx[i]], &t);
		if (recolour_tier_of(t) > r->upto)
			continue ;
		e = one_target(r->cfg->target[r->idx[i]], r);
		if (first == ERR_OK)
			first = e;
	}
	return (first);
}

/* B7: <cache>/huewire/scheme.json = scheme_cache_json(s, digest), digest
** = first 16 hex of sha256_hex(scheme_json(s)), via files_write (only
** when bytes change); its error is kept only when err has none yet */
static t_err	scheme_cache_write(const t_schemes *s, t_text *err)
{
	char	pathbuf[PATH_MAX_LEN];
	t_text	path;
	char	*buf;
	t_text	json;
	t_err	e;

	/* 1. where the cache file lives */
	path = text_init(pathbuf, sizeof(pathbuf));
	e = paths_dir(XDG_CACHE, &path);
	if (e == ERR_OK)
	{
		text_put(&path, "/huewire/scheme.json");
		if (path.full)
			e = ERR_NO_SPACE;
	}
	if (e != ERR_OK)
	{
		if (err->len == 0)
			text_put(err, "huewire: recolour: cannot find cache folder\n");
		return (e);
	}
	/* 2. digest over scheme_json(s), then render scheme_cache_json(s) */
	char	hex[65];
	char	digest[RECOLOUR_DIGEST_LEN + 1];

	buf = malloc(RECOLOUR_JSON_CAP);
	if (buf == NULL)
	{
		if (err->len == 0)
			text_put(err, "huewire: recolour: out of memory\n");
		return (ERR_NO_SPACE);
	}
	json = text_init(buf, RECOLOUR_JSON_CAP);
	scheme_json(s, &json);
	if (!json.full)
	{
		sha256_hex(json.data, json.len, hex);
		memcpy(digest, hex, RECOLOUR_DIGEST_LEN);
		digest[RECOLOUR_DIGEST_LEN] = '\0';
		json = text_init(buf, RECOLOUR_JSON_CAP);
		scheme_cache_json(s, digest, &json);
	}
	if (json.full)
	{
		free(buf);
		if (err->len == 0)
			text_put(err, "huewire: recolour: scheme JSON too big\n");
		return (ERR_NO_SPACE);
	}
	/* 3. write atomically only when the bytes change */
	bool	changed;

	changed = false;
	e = files_write(path.data, json.data, json.len, &changed);
	free(buf);
	if (e != ERR_OK && err->len == 0)
		text_putf(err, "huewire: recolour: cannot write %s\n", path.data);
	return (e);
}

t_err	recolour_run(t_tier upto, const t_schemes *s, t_apply_log *log)
{
	t_config	cfg;
	t_run		r;
	t_err		e;
	t_err		je;
	bool		ok;

	assert(s != NULL && log != NULL && "recolour_run: NULL argument");
	e = config_load(&cfg, &log->err);
	if (e != ERR_OK)
	{
		if (log->err.len > 0 && log->err.data[log->err.len - 1] != '\n')
			text_put(&log->err, "\n");
		return (e);
	}
	r = (t_run){&cfg, s, upto, {0}, 0, log, {{0}, {0}, false}};
	if (!names_check(&cfg, r.idx, &r.n, &log->err))
		return (ERR_BAD_INPUT);
	r.sub.out = (t_text){malloc(RECOLOUR_OUT_CAP), RECOLOUR_OUT_CAP, 0, false};
	r.sub.err = (t_text){malloc(RECOLOUR_ERR_CAP), RECOLOUR_ERR_CAP, 0, false};
	ok = r.sub.out.data != NULL && r.sub.err.data != NULL;
	if (!ok)
		text_put(&log->err, "huewire: recolour: out of memory\n");
	e = ERR_NO_SPACE;
	if (ok)
		e = names_run(&r);
	free(r.sub.out.data);
	free(r.sub.err.data);
	if (ok)
	{
		je = scheme_cache_write(s, &log->err);
		if (e == ERR_OK)
			e = je;
	}
	return (e);
}
