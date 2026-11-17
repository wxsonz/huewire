/* B1: de_kde_read parses kdeglobals [General] ColorScheme and plasmarc
** [Theme] name as KConfig does: other groups, comments, last value wins,
** spaces around =, CRLF, [$...] suffixes, missing files.
** sys/de_kde/CONTRACT.md */
#include "de_kde_test.h"

static void	write_ini(const char *dir, const char *name, const char *body)
{
	char	path[PATH_MAX_LEN];

	snprintf(path, sizeof(path), "%s/%s", dir, name);
	dk_write_bytes(path, body, strlen(body), 0644);
}

static void	check_read(const char *label, const char *dir,
			const char *want_scheme, const char *want_style)
{
	t_kde_in	k;
	t_err		err;
	char		msg[512];

	memset(&k, 0xaa, sizeof(k));
	err = de_kde_read(dir, &k);
	snprintf(msg, sizeof(msg), "%s: got %s, want ERR_OK", label, dk_err(err));
	HW_CHECK(err == ERR_OK, msg);
	HW_CHECK(strcmp(k.scheme, want_scheme) == 0, label);
	HW_CHECK(strcmp(k.style, want_style) == 0, label);
}

int	main(void)
{
	char	cfg[DK_PATH_LEN];

	hw_session_begin();
	/* 1. missing files give "" */
	snprintf(cfg, sizeof(cfg), "%s/empty_cfg", g_hw_session);
	dk_mkdir_p(cfg);
	check_read("B1 missing files", cfg, "", "");
	/* 2. standard [General] ColorScheme and [Theme] name */
	write_ini(cfg, "kdeglobals", "[General]\nColorScheme=HuewireB\n");
	write_ini(cfg, "plasmarc", "[Theme]\nname=HuewireA\n");
	check_read("B1 basic", cfg, "HuewireB", "HuewireA");
	/* 3. key before any group or in another group, plus comments */
	write_ini(cfg, "kdeglobals",
		"ColorScheme=BeforeGroup\n"
		"# [General]\n"
		"[KDE]\n"
		"ColorScheme=WrongGroup\n"
		"[General][Sub]\n"
		"ColorScheme=SubGroup\n"
		"[General]\n"
		"# ColorScheme=CommentedOut\n"
		"  #ColorScheme=IndentedComment\n"
		"other=1\n");
	write_ini(cfg, "plasmarc",
		"[General]\nname=WrongGroup\n"
		"[Theme]\n# name=Commented\n");
	check_read("B1 comments and other groups", cfg, "", "");
	/* 4. [General] twice (last wins), spaces around =, CRLF, no final NL */
	write_ini(cfg, "kdeglobals",
		"[General]\r\n"
		"ColorScheme = FirstOne\r\n"
		"[Other]\r\n"
		"ColorScheme = Ignored\r\n"
		"[General]\r\n"
		"ColorScheme\t=\tBreeze Dark  ");
	write_ini(cfg, "plasmarc",
		"[Theme]\r\n"
		"name = first\r\n"
		"[Theme]\r\n"
		"name = second-style\r\n");
	check_read("B1 twice last wins spaces crlf", cfg,
		"Breeze Dark", "second-style");
	/* 5. [$...] suffixes count as the key; locale [en_US] does not */
	write_ini(cfg, "kdeglobals",
		"[General]\n"
		"ColorScheme[$e]=FromDollarE\n"
		"ColorScheme[en_US]=FromLocale\n");
	write_ini(cfg, "plasmarc",
		"[Theme]\n"
		"name[$i] = ImmutableStyle\n");
	check_read("B1 [$e] suffix", cfg, "FromDollarE", "ImmutableStyle");
	/* 6. empty value overrides earlier value */
	write_ini(cfg, "kdeglobals",
		"[General]\nColorScheme=Earlier\nColorScheme=\n");
	write_ini(cfg, "plasmarc",
		"[Theme]\nname=Earlier\nname=   \n");
	check_read("B1 empty later value", cfg, "", "");
	return (hw_done());
}
