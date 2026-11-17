/* tests/core/config/hermes_test.h: hermes helpers for core/config's
** tests. core/config/CONTRACT.md */
#ifndef HERMES_TEST_H
# define HERMES_TEST_H

# include "config_test.h"

/* 1 when skin[0] is the default one (no home, no skin, no keep) and there
** is no other skin and no hermes_*_theme */
static inline int	cfg_hermes_is_defaults(const t_config *c)
{
	return (c->nskins == 1 && c->skin[0].home[0] == '\0'
		&& c->skin[0].skin[0] == '\0' && c->skin[0].nkeep == 0
		&& c->hermes_light_theme[0] == '\0'
		&& c->hermes_dark_theme[0] == '\0');
}

/* 1 when c->skin[i] is home, skin and the keys in keep (a NULL-ended
** list); prints what came back otherwise */
static inline int	cfg_skin_is(const t_config *c, uint32_t i,
			const char *home, const char *skin, const char *const *keep)
{
	uint32_t	n;

	n = 0;
	while (keep[n] != NULL)
		n++;
	if (i >= c->nskins || i >= HERMES_SKINS_MAX)
	{
		fprintf(stderr, "skin[%u]: only %u skins\n", i, c->nskins);
		return (0);
	}
	if (strcmp(c->skin[i].home, home) != 0
		|| strcmp(c->skin[i].skin, skin) != 0 || c->skin[i].nkeep != n)
	{
		fprintf(stderr, "skin[%u]: got home \"%.80s\" skin \"%.80s\" "
			"nkeep %u, want \"%s\" \"%s\" %u\n", i, c->skin[i].home,
			c->skin[i].skin, c->skin[i].nkeep, home, skin, n);
		return (0);
	}
	for (n = 0; keep[n] != NULL; n++)
		if (strcmp(c->skin[i].keep[n], keep[n]) != 0)
		{
			fprintf(stderr, "skin[%u].keep[%u]: got \"%.70s\", want "
				"\"%s\"\n", i, n, c->skin[i].keep[n], keep[n]);
			return (0);
		}
	return (1);
}

/* parses s, wants ERR_BAD_INPUT and the defaults in out */
static inline void	cfg_rejects_at(const char *s, const char *what,
			const char *file, int at)
{
	t_config	c;
	t_err		e;

	e = cfg_parse(s, &c);
	if (e != ERR_BAD_INPUT)
	{
		fprintf(stderr, "%s:%d: %s: got err %d, want ERR_BAD_INPUT\n",
			file, at, what, (int)e);
		g_hw_failed++;
	}
	else if (!cfg_is_defaults(&c) || !cfg_hermes_is_defaults(&c))
	{
		fprintf(stderr, "%s:%d: %s: out is not the defaults\n",
			file, at, what);
		g_hw_failed++;
	}
}

# define CFG_REJECTS(s, what) cfg_rejects_at((s), (what), __FILE__, __LINE__)

/* writes n copies of ch then a NUL into buf */
static inline char	*cfg_fill(char *buf, char ch, size_t n)
{
	memset(buf, ch, n);
	buf[n] = '\0';
	return (buf);
}

#endif
