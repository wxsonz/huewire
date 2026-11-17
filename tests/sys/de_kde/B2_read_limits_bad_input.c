/* B2: de_kde_read refuses names >= NAME_MAX_LEN and files > 1 MiB
** with ERR_BAD_INPUT, leaving k untouched. sys/de_kde/CONTRACT.md */
#include "de_kde_test.h"

#define ONE_MIB ((size_t)1024 * 1024)

int	main(void)
{
	char		cfg[DK_PATH_LEN];
	char		path[PATH_MAX_LEN];
	char		*big;
	t_kde_in	k;
	t_err		err;
	char		long_name[NAME_MAX_LEN + 8];
	size_t		hdr_len;

	hw_session_begin();
	snprintf(cfg, sizeof(cfg), "%s/cfg", g_hw_session);
	dk_mkdir_p(cfg);
	/* 1. 255-byte name fits; 256-byte name (>= NAME_MAX_LEN) is refused */
	memset(long_name, 'a', NAME_MAX_LEN - 1);
	long_name[NAME_MAX_LEN - 1] = '\0';
	snprintf(path, sizeof(path), "%s/kdeglobals", cfg);
	{
		char	body[2 * NAME_MAX_LEN + 64];

		snprintf(body, sizeof(body), "[General]\nColorScheme=%s\n", long_name);
		dk_write_bytes(path, body, strlen(body), 0644);
	}
	memset(&k, 0, sizeof(k));
	err = de_kde_read(cfg, &k);
	HW_CHECK(err == ERR_OK, "255-byte scheme succeeds");
	HW_CHECK(strcmp(k.scheme, long_name) == 0, "255-byte scheme matches");
	memset(long_name, 'b', NAME_MAX_LEN);
	long_name[NAME_MAX_LEN] = '\0';
	{
		char	body[2 * NAME_MAX_LEN + 64];

		snprintf(body, sizeof(body), "[General]\nColorScheme=%s\n", long_name);
		dk_write_bytes(path, body, strlen(body), 0644);
	}
	snprintf(k.scheme, sizeof(k.scheme), "keep");
	snprintf(k.style, sizeof(k.style), "keep-style");
	err = de_kde_read(cfg, &k);
	HW_CHECK(err == ERR_BAD_INPUT, "256-byte scheme gives ERR_BAD_INPUT");
	HW_CHECK(strcmp(k.scheme, "keep") == 0, "k->scheme untouched on error");
	HW_CHECK(strcmp(k.style, "keep-style") == 0, "k->style untouched on error");
	/* 2. same check for plasmarc [Theme] name */
	dk_write_bytes(path, "[General]\nColorScheme=Ok\n", 25, 0644);
	snprintf(path, sizeof(path), "%s/plasmarc", cfg);
	{
		char	body[2 * NAME_MAX_LEN + 64];

		snprintf(body, sizeof(body), "[Theme]\nname=%s\n", long_name);
		dk_write_bytes(path, body, strlen(body), 0644);
	}
	err = de_kde_read(cfg, &k);
	HW_CHECK(err == ERR_BAD_INPUT, "256-byte style gives ERR_BAD_INPUT");
	HW_CHECK(strcmp(k.scheme, "keep") == 0, "k->scheme untouched on style err");
	/* 3. file of exact 1 MiB succeeds; 1 MiB + 1 gives ERR_BAD_INPUT */
	big = malloc(ONE_MIB + 2);
	HW_CHECK(big != NULL, "malloc 1 MiB + 2");
	if (big == NULL)
		return (hw_done());
	hdr_len = strlen("[Theme]\nname=ExactMiB\n");
	memcpy(big, "[Theme]\nname=ExactMiB\n", hdr_len);
	memset(big + hdr_len, '#', ONE_MIB - hdr_len);
	dk_write_bytes(path, big, ONE_MIB, 0644);
	err = de_kde_read(cfg, &k);
	HW_CHECK(err == ERR_OK, "exact 1 MiB plasmarc succeeds");
	HW_CHECK(strcmp(k.style, "ExactMiB") == 0, "exact 1 MiB parsed");
	big[ONE_MIB] = '#';
	dk_write_bytes(path, big, ONE_MIB + 1, 0644);
	err = de_kde_read(cfg, &k);
	HW_CHECK(err == ERR_BAD_INPUT, "1 MiB + 1 plasmarc gives ERR_BAD_INPUT");
	/* 4. kdeglobals > 1 MiB also gives ERR_BAD_INPUT */
	dk_write_bytes(path, "[Theme]\nname=Ok\n", 16, 0644);
	snprintf(path, sizeof(path), "%s/kdeglobals", cfg);
	dk_write_bytes(path, big, ONE_MIB + 1, 0644);
	err = de_kde_read(cfg, &k);
	HW_CHECK(err == ERR_BAD_INPUT, "1 MiB + 1 kdeglobals gives ERR_BAD_INPUT");
	free(big);
	return (hw_done());
}
