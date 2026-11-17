/* tests/sys/config/hermes_test.h: helpers for the hermes skin tests (B5,
** B6): folders and files under $HOME, loading, checking a skin.
** sys/config/CONTRACT.md */
#ifndef HERMES_TEST_H
# define HERMES_TEST_H

# include "config_test.h"

/* config_load into c; prints what it returned */
static inline t_err	hm_load(const char *what, t_config *c)
{
	t_text	err;
	t_err	r;

	err = ct_reset(c);
	r = config_load(c, &err);
	if (r != ERR_OK)
		fprintf(stderr, "%s: config_load returned %d (err: %.300s)\n",
			what, (int)r, g_err_buf);
	return (r);
}

/* $HOME/<sub> made as a folder, with its parents */
static inline void	hm_mkdir(const char *sub)
{
	char	path[PATH_MAX_LEN];
	char	*p;

	ct_home(path, sizeof(path), sub);
	for (p = path + strlen(ct_env("HOME")) + 1; *p != '\0'; p++)
	{
		if (*p != '/')
			continue ;
		*p = '\0';
		mkdir(path, 0755);
		*p = '/';
	}
	mkdir(path, 0755);
}

/* $HOME/<dir>/config.yaml holding text (the folder is made) */
static inline void	hm_yaml(const char *dir, const char *text)
{
	char	path[PATH_MAX_LEN];
	char	sub[PATH_MAX_LEN];
	FILE	*f;

	hm_mkdir(dir);
	snprintf(sub, sizeof(sub), "%s/config.yaml", dir);
	ct_home(path, sizeof(path), sub);
	f = fopen(path, "wb");
	if (f == NULL || fputs(text, f) == EOF || fclose(f) != 0)
	{
		perror(path);
		exit(2);
	}
}

/* $HOME/<dir>/config.yaml as a folder (not a file) */
static inline void	hm_yaml_as_folder(const char *dir)
{
	char	sub[PATH_MAX_LEN];

	snprintf(sub, sizeof(sub), "%s/config.yaml", dir);
	hm_mkdir(sub);
}

/* skin i must be this home and this skin name */
static inline void	hm_check_skin(const t_config *c, uint32_t i,
	const char *home, const char *skin, const char *what)
{
	char	msg[160];

	if (i >= c->nskins)
		return ;
	if (strcmp(c->skin[i].home, home) != 0)
		fprintf(stderr, "%s: skin %u home '%.300s', want '%.300s'\n",
			what, i, c->skin[i].home, home);
	snprintf(msg, sizeof(msg), "%s: skin %u home", what, i);
	HW_CHECK(strcmp(c->skin[i].home, home) == 0, msg);
	if (strcmp(c->skin[i].skin, skin) != 0)
		fprintf(stderr, "%s: skin %u name '%.100s', want '%s'\n",
			what, i, c->skin[i].skin, skin);
	snprintf(msg, sizeof(msg), "%s: skin %u name", what, i);
	HW_CHECK(strcmp(c->skin[i].skin, skin) == 0, msg);
}

/* the count of skins, with a line saying what it was */
static inline void	hm_check_count(const t_config *c, uint32_t want,
	const char *what)
{
	char	msg[160];

	if (c->nskins != want)
		fprintf(stderr, "%s: nskins %u, want %u\n", what,
			(unsigned)c->nskins, (unsigned)want);
	snprintf(msg, sizeof(msg), "%s: %u skin(s)", what, (unsigned)want);
	HW_CHECK(c->nskins == want, msg);
}

#endif
