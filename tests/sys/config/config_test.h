/* tests/sys/config/config_test.h: small helpers shared by the sys/config
** tests: write the config file, make folders, check a t_config.
** sys/config/CONTRACT.md */
#ifndef CONFIG_TEST_H
# define CONFIG_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/text/text.h"
# include "../../../sys/config/sysconfig.h"

# define ERR_BUF 16384

static char	g_err_buf[ERR_BUF];

/* a fresh err text and an out full of junk, so nothing passes by luck */
static inline t_text	ct_reset(t_config *out)
{
	memset(out, 0xAB, sizeof(*out));
	memset(g_err_buf, 0, sizeof(g_err_buf));
	return (text_init(g_err_buf, sizeof(g_err_buf)));
}

static inline const char	*ct_env(const char *var)
{
	const char	*v;

	v = getenv(var);
	return (v ? v : "");
}

/* "$XDG_CONFIG_HOME/huewire/config.toml" into buf */
static inline void	ct_config_path(char *buf, size_t cap)
{
	snprintf(buf, cap, "%s/huewire/config.toml", ct_env("XDG_CONFIG_HOME"));
}

static inline void	ct_mkdir_huewire(void)
{
	char	path[PATH_MAX_LEN];

	snprintf(path, sizeof(path), "%s/huewire", ct_env("XDG_CONFIG_HOME"));
	mkdir(path, 0755);
}

/* writes len bytes as the config file; exits 2 if it can't */
static inline void	ct_write_config(const char *data, size_t len)
{
	char	path[PATH_MAX_LEN];
	FILE	*f;

	ct_mkdir_huewire();
	ct_config_path(path, sizeof(path));
	f = fopen(path, "wb");
	if (f == NULL || fwrite(data, 1, len, f) != len || fclose(f) != 0)
	{
		perror(path);
		exit(2);
	}
}

static inline void	ct_write_config_str(const char *s)
{
	ct_write_config(s, strlen(s));
}

/* "$HOME/<sub>" into buf ("$HOME" when sub is empty) */
static inline void	ct_home(char *buf, size_t cap, const char *sub)
{
	if (sub[0] == '\0')
		snprintf(buf, cap, "%s", ct_env("HOME"));
	else
		snprintf(buf, cap, "%s/%s", ct_env("HOME"), sub);
}

/* gcs's defaults: accent blue, both sides dark, one account */
static inline void	ct_check_default_settings(const t_config *c)
{
	HW_CHECK(c->accent == ACCENT_BLUE, "default accent is blue");
	HW_CHECK(c->kde_side == SIDE_DARK, "default kde_side is dark");
	HW_CHECK(c->claude_side == SIDE_DARK, "default claude_side is dark");
	HW_CHECK(c->naccounts == 1, "default is one account");
	if (c->naccounts >= 1)
		HW_CHECK(c->account[0].colour == ACCENT_BLUE,
			"default account wears the accent (blue)");
}

static inline int	ct_has(const char *hay, const char *needle)
{
	return (strstr(hay, needle) != NULL);
}

#endif
