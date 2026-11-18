/* B2: no file and a Ghostty config seeds fav without writing anything;
** fallback to config.ghostty; no Ghostty config gives empty.
** sys/marks/CONTRACT.md */
#include "marks_test.h"

static void	test_no_config(void)
{
	static t_marks	got;
	char			buf[128];

	mk_clear();
	mk_loads("no file, no ghostty", &got, ERR_OK);
	HW_CHECK(got.nfav == 0 && got.nrecent == 0 && got.nhidden == 0,
		"expected all empty when no files exist");
	HW_CHECK(mk_read(buf, sizeof(buf)) < 0,
		"marks_load wrote a marks file");
}

static void	test_contract_example(void)
{
	static t_marks	got;
	char			buf[128];
	const char		*cfg;
	const char		*want[5];
	uint32_t		i;

	mk_clear();
	cfg = "font-size = 13\n"
		"theme = Kanagawa Wave\n"
		"# a comment mentioning theme\n"
		"# theme = Rose Pine\n"
		"  #theme=Ayu\n"
		"theme-dir = ignored\n"
		"theme = Rose Pine\n"
		"theme = light:A,dark:B\n"
		"# theme = light:A,dark:B\n";
	mk_put_ghostty("config", cfg, strlen(cfg));
	mk_loads("ghostty seed", &got, ERR_OK);
	want[0] = "Kanagawa Wave";
	want[1] = "Rose Pine";
	want[2] = "Ayu";
	want[3] = "A";
	want[4] = "B";
	HW_CHECK(got.nfav == 5 && got.nrecent == 0 && got.nhidden == 0,
		"wrong counts from ghostty seed");
	for (i = 0; i < 5 && i < got.nfav; i++)
		HW_CHECK(strcmp(got.fav[i], want[i]) == 0, "wrong seeded fav");
	HW_CHECK(mk_read(buf, sizeof(buf)) < 0,
		"marks_load must not save seeded marks");
}

static void	test_config_ghostty_fallback(void)
{
	static t_marks	got;
	const char		*cfg_alt;
	const char		*cfg_main;

	mk_clear();
	cfg_alt = "theme = Alt Theme\n";
	mk_put_ghostty("config.ghostty", cfg_alt, strlen(cfg_alt));
	mk_loads("config.ghostty fallback", &got, ERR_OK);
	HW_CHECK(got.nfav == 1 && strcmp(got.fav[0], "Alt Theme") == 0,
		"config.ghostty fallback failed");
	cfg_main = "theme = Main Theme\n";
	mk_put_ghostty("config", cfg_main, strlen(cfg_main));
	mk_loads("config beats config.ghostty", &got, ERR_OK);
	HW_CHECK(got.nfav == 1 && strcmp(got.fav[0], "Main Theme") == 0,
		"ghostty/config should take precedence over config.ghostty");
}

int	main(void)
{
	hw_session_begin();
	test_no_config();
	test_contract_example();
	test_config_ghostty_fallback();
	return (hw_done());
}
