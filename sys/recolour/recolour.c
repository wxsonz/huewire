/* sys/recolour/recolour.c: applies schemes to the config's targets, tier
** by tier. sys/recolour/CONTRACT.md */
#define _POSIX_C_SOURCE 200809L
#include "recolour.h"
#include "../../core/scheme/scheme.h"
#include "../../core/sha256/sha256.h"
#include "../../core/text/text.h"
#include "../config/sysconfig.h"
#include "../files/files.h"
#include "../paths/paths.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define RECOLOUR_OUT_CAP ((size_t)16384)
#define RECOLOUR_ERR_CAP ((size_t)4096)
/* room for a pair's scheme_cache_json even with worst-case escaping */
#define RECOLOUR_JSON_CAP ((size_t)131072)
#define RECOLOUR_DIGEST_LEN ((size_t)16)

/* what one forked child sends back over its pipe (B8) */
typedef struct s_child_hdr
{
	t_err		err;
	uint32_t	out_len;
	uint32_t	err_len;
	bool		reload_failed;
}	t_child_hdr;

#define RECOLOUR_MSG_CAP \
	(sizeof(t_child_hdr) + RECOLOUR_OUT_CAP + RECOLOUR_ERR_CAP)

/* one running child and the pipe reading its result */
typedef struct s_child
{
	const char	*name;
	pid_t		pid;
	int			fd;
	char		*buf;
	size_t		got;
	bool		ok;
}	t_child;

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
	[TARGET_VESKTOP] = TIER_LIVE,
	[TARGET_SWAY] = TIER_LIVE,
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
	t_err			first;
}	t_run;

/* whether t runs when recolouring up to upto (B9: spicetify runs live at
** every tier below TIER_ALL) */
static bool	target_wanted(t_target t, t_tier upto)
{
	if (t == TARGET_SPICETIFY)
		return (true);
	return (recolour_tier_of(t) <= upto);
}

/* apply one target: spicetify below TIER_ALL only updates DevTools (B9) */
static t_err	target_apply(t_target t, t_tier upto, const t_schemes *s,
					t_apply_log *log)
{
	if (t == TARGET_SPICETIFY && upto < TIER_ALL)
		return (apply_live(t, s, log));
	return (apply_run(t, s, log));
}

/* folds one target's result into the run's log and keeps the first error */
static void	target_fold(const char *name, t_err e, const t_apply_log *sub,
				t_run *r)
{
	out_copy(name, &sub->out, &r->log->out);
	err_copy(&sub->err, &r->log->err);
	r->log->reload_failed = r->log->reload_failed || sub->reload_failed;
	if (r->first == ERR_OK)
		r->first = e;
}

/* one name's target, in a log of its own, folded into the run's log */
static void	one_target(const char *name, t_run *r)
{
	t_target	t;
	t_err		e;

	apply_target_named(name, &t);
	r->sub.out = text_init(r->sub.out.data, r->sub.out.cap);
	r->sub.err = text_init(r->sub.err.data, r->sub.err.cap);
	r->sub.reload_failed = false;
	e = target_apply(t, r->upto, r->s, &r->sub);
	target_fold(name, e, &r->sub, r);
}

static bool	write_all(int fd, const void *data, size_t len)
{
	const char	*p;
	size_t		done;
	ssize_t		n;

	p = data;
	done = 0;
	while (done < len)
	{
		n = write(fd, p + done, len - done);
		if (n < 0 && errno == EINTR)
			continue ;
		if (n <= 0)
			return (false);
		done += (size_t)n;
	}
	return (true);
}

static void	child_run(const char *name, t_run *r, int wfd)
{
	t_target	t;
	t_err		e;
	t_child_hdr	hdr;

	apply_target_named(name, &t);
	r->sub.out = text_init(r->sub.out.data, r->sub.out.cap);
	r->sub.err = text_init(r->sub.err.data, r->sub.err.cap);
	r->sub.reload_failed = false;
	e = target_apply(t, r->upto, r->s, &r->sub);
	memset(&hdr, 0, sizeof(hdr));
	hdr.err = e;
	hdr.out_len = (uint32_t)r->sub.out.len;
	hdr.err_len = (uint32_t)r->sub.err.len;
	hdr.reload_failed = r->sub.reload_failed;
	if (write_all(wfd, &hdr, sizeof(hdr))
		&& write_all(wfd, r->sub.out.data, hdr.out_len))
		(void)write_all(wfd, r->sub.err.data, hdr.err_len);
	close(wfd);
	_exit(0);
}

/* spawns one child for name; false (nothing leaked or left open) when
** malloc, pipe or fork fails so the caller falls back to one by one */
static bool	child_spawn(const char *name, t_run *r, t_child *kids,
				uint32_t count)
{
	char		*buf;
	int			pfd[2];
	pid_t		pid;
	uint32_t	j;

	/* 1. buffer and non-blocking, close-on-exec pipe */
	buf = malloc(RECOLOUR_MSG_CAP);
	if (buf == NULL)
		return (false);
	if (pipe(pfd) != 0)
	{
		free(buf);
		return (false);
	}
	fcntl(pfd[0], F_SETFD, FD_CLOEXEC);
	fcntl(pfd[0], F_SETFL, O_NONBLOCK);
	fcntl(pfd[1], F_SETFD, FD_CLOEXEC);
	/* 2. fork: child closes prior read ends, runs target, writes, _exits */
	pid = fork();
	if (pid < 0)
	{
		close(pfd[0]);
		close(pfd[1]);
		free(buf);
		return (false);
	}
	if (pid == 0)
	{
		close(pfd[0]);
		for (j = 0; j < count; j++)
		{
			if (kids[j].fd >= 0)
				close(kids[j].fd);
		}
		free(buf);
		child_run(name, r, pfd[1]);
	}
	/* 3. parent keeps read end and buffer */
	close(pfd[1]);
	kids[count].name = name;
	kids[count].pid = pid;
	kids[count].fd = pfd[0];
	kids[count].buf = buf;
	kids[count].got = 0;
	kids[count].ok = false;
	return (true);
}

static void	child_drain(t_child *c)
{
	char	drop[256];
	ssize_t	n;

	while (1)
	{
		if (c->got < RECOLOUR_MSG_CAP)
			n = read(c->fd, c->buf + c->got, RECOLOUR_MSG_CAP - c->got);
		else
			n = read(c->fd, drop, sizeof(drop));
		if (n > 0)
		{
			if (c->got < RECOLOUR_MSG_CAP)
				c->got += (size_t)n;
		}
		else if (n == 0)
		{
			close(c->fd);
			c->fd = -1;
			return ;
		}
		else
		{
			if (errno == EINTR)
				continue ;
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return ;
			close(c->fd);
			c->fd = -1;
			return ;
		}
	}
}

static void	children_collect(t_child *kids, uint32_t count)
{
	struct pollfd	pfds[TARGETS_MAX];
	uint32_t		map[TARGETS_MAX];
	nfds_t			nfds;
	nfds_t			p;
	uint32_t		i;

	/* 1. drain every pipe with poll until all close */
	while (1)
	{
		nfds = 0;
		for (i = 0; i < count; i++)
		{
			if (kids[i].fd < 0)
				continue ;
			pfds[nfds].fd = kids[i].fd;
			pfds[nfds].events = POLLIN;
			pfds[nfds].revents = 0;
			map[nfds] = i;
			nfds++;
		}
		if (nfds == 0)
			break ;
		if (poll(pfds, nfds, -1) < 0)
		{
			if (errno == EINTR)
				continue ;
			for (i = 0; i < count; i++)
			{
				if (kids[i].fd >= 0)
				{
					close(kids[i].fd);
					kids[i].fd = -1;
				}
			}
			break ;
		}
		for (p = 0; p < nfds; p++)
		{
			if (pfds[p].revents != 0)
				child_drain(&kids[map[p]]);
		}
	}
	/* 2. wait for every child so no zombie stays behind */
	for (i = 0; i < count; i++)
	{
		int		status;
		pid_t	wp;

		status = 0;
		wp = waitpid(kids[i].pid, &status, 0);
		while (wp < 0 && errno == EINTR)
			wp = waitpid(kids[i].pid, &status, 0);
		kids[i].ok = (wp == kids[i].pid
				&& WIFEXITED(status) && WEXITSTATUS(status) == 0);
	}
}

static void	children_fold(t_child *kids, uint32_t count, t_run *r)
{
	uint32_t	i;
	t_child_hdr	hdr;
	t_apply_log	sub;

	for (i = 0; i < count; i++)
	{
		if (kids[i].ok && kids[i].got >= sizeof(hdr))
		{
			memcpy(&hdr, kids[i].buf, sizeof(hdr));
			if (hdr.out_len < RECOLOUR_OUT_CAP
				&& hdr.err_len < RECOLOUR_ERR_CAP
				&& kids[i].got == sizeof(hdr) + hdr.out_len + hdr.err_len)
			{
				memcpy(r->sub.out.data, kids[i].buf + sizeof(hdr),
					hdr.out_len);
				r->sub.out.data[hdr.out_len] = '\0';
				r->sub.out.len = hdr.out_len;
				memcpy(r->sub.err.data,
					kids[i].buf + sizeof(hdr) + hdr.out_len, hdr.err_len);
				r->sub.err.data[hdr.err_len] = '\0';
				r->sub.err.len = hdr.err_len;
				sub.out = r->sub.out;
				sub.err = r->sub.err;
				sub.reload_failed = hdr.reload_failed;
				target_fold(kids[i].name, hdr.err, &sub, r);
				free(kids[i].buf);
				continue ;
			}
		}
		r->sub.out = text_init(r->sub.out.data, r->sub.out.cap);
		r->sub.err = text_init(r->sub.err.data, r->sub.err.cap);
		text_putf(&r->sub.err, "huewire: %s: worker failed\n", kids[i].name);
		r->sub.reload_failed = false;
		target_fold(kids[i].name, ERR_IO, &r->sub, r);
		free(kids[i].buf);
	}
}

static bool	is_recording(void)
{
	const char	*record;

	record = getenv("HUEWIRE_RECORD");
	return (record != NULL && record[0] != '\0');
}

/* each selected target up to the tier; parallel when not recording (B8),
** else one by one */
static t_err	names_run(t_run *r)
{
	const char	*sel[TARGETS_MAX];
	uint32_t	nsel;
	uint32_t	i;
	t_target	t;

	/* 1. collect selected targets in config order */
	nsel = 0;
	for (i = 0; i < r->n; i++)
	{
		apply_target_named(r->cfg->target[r->idx[i]], &t);
		if (target_wanted(t, r->upto))
			sel[nsel++] = r->cfg->target[r->idx[i]];
	}
	/* 2. when recording, run one by one */
	r->first = ERR_OK;
	if (is_recording())
	{
		for (i = 0; i < nsel; i++)
			one_target(sel[i], r);
		return (r->first);
	}
	/* 3. not recording: fork each selected target, fall back on failure */
	t_child		kids[TARGETS_MAX];
	uint32_t	nkids;

	nkids = 0;
	while (nkids < nsel && child_spawn(sel[nkids], r, kids, nkids))
		nkids++;
	if (nkids > 0)
	{
		children_collect(kids, nkids);
		children_fold(kids, nkids, r);
	}
	for (i = nkids; i < nsel; i++)
		one_target(sel[i], r);
	return (r->first);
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
	r = (t_run){&cfg, s, upto, {0}, 0, log, {{0}, {0}, false}, ERR_OK};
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
