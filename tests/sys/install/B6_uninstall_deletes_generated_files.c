/* B6: uninstall deletes what sys/apply writes for the app (both single and
** pair names, even if a later apply was single), <cache>/huewire/scheme.json
** once no record is left, and then-empty folders named huewire*, without
** deleting non-huewire parent folders or user files. */
#include "install_test.h"

static void	test_deletes_generated_and_scheme_json(void)
{
	static const t_target	targets[] = {
		TARGET_TMUX, TARGET_GHOSTTY, TARGET_MAKO, TARGET_FUZZEL, TARGET_NVIM
	};
	t_schemes				pair;
	t_schemes				single;
	t_tlog					tl;
	char					p[PATH_MAX_LEN];
	char					keep[PATH_MAX_LEN];
	size_t					i;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"ghostty\", \"mako\", \"fuzzel\", "
		"\"nvim\"]\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");

	/* apply a pair (creates huewire-light/dark too), then a single scheme */
	pair = at_pair(1, 2);
	single = at_single(3);
	for (i = 0; i < sizeof(targets) / sizeof(targets[0]); i++)
	{
		at_log_init(&tl);
		HW_CHECK(apply_run(targets[i], &pair, &tl.log) == ERR_OK,
			"apply pair failed");
		at_log_init(&tl);
		HW_CHECK(apply_run(targets[i], &single, &tl.log) == ERR_OK,
			"apply single failed");
	}
	/* recolour also leaves <cache>/huewire/scheme.json */
	it_cache_path(p, sizeof(p), "huewire/scheme.json");
	it_write(p, "{\"single\": {}}\n", 15);
	/* a user file alongside mako/huewire must stay, and mako/ stays */
	it_cpath(keep, sizeof(keep), "mako/user-note");
	it_write(keep, "keep me\n", 8);

	/* sanity check: generated files exist before uninstall */
	it_cpath(p, sizeof(p), "tmux/huewire-light.conf");
	HW_CHECK(at_exists(p), "missing tmux pair file before uninstall");
	it_cpath(p, sizeof(p), "ghostty/huewire-dark");
	HW_CHECK(at_exists(p), "missing ghostty pair file before uninstall");
	it_cache_path(p, sizeof(p), "huewire/nvim-stamp");
	HW_CHECK(at_exists(p), "missing nvim-stamp before uninstall");
	it_cache_path(p, sizeof(p), "huewire/scheme.json");
	HW_CHECK(at_exists(p), "missing scheme.json before uninstall");

	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall failed");

	/* tmux: single + pair */
	it_cpath(p, sizeof(p), "tmux/huewire.conf");
	HW_CHECK(!at_exists(p), "tmux/huewire.conf not deleted");
	it_cpath(p, sizeof(p), "tmux/huewire-light.conf");
	HW_CHECK(!at_exists(p), "tmux/huewire-light.conf not deleted");
	it_cpath(p, sizeof(p), "tmux/huewire-dark.conf");
	HW_CHECK(!at_exists(p), "tmux/huewire-dark.conf not deleted");

	/* ghostty: single + pair */
	it_cpath(p, sizeof(p), "ghostty/huewire.conf");
	HW_CHECK(!at_exists(p), "ghostty/huewire.conf not deleted");
	it_cpath(p, sizeof(p), "ghostty/huewire-light");
	HW_CHECK(!at_exists(p), "ghostty/huewire-light not deleted");
	it_cpath(p, sizeof(p), "ghostty/huewire-dark");
	HW_CHECK(!at_exists(p), "ghostty/huewire-dark not deleted");

	/* mako, fuzzel */
	it_cpath(p, sizeof(p), "mako/huewire");
	HW_CHECK(!at_exists(p), "mako/huewire not deleted");
	it_cpath(p, sizeof(p), "fuzzel/huewire.ini");
	HW_CHECK(!at_exists(p), "fuzzel/huewire.ini not deleted");
	HW_CHECK(it_same_bytes(keep, "keep me\n", 8),
		"uninstall touched non-huewire file");

	/* nvim + scheme.json + empty huewire cache folder */
	it_cpath(p, sizeof(p), "nvim/lua/huewire_palette.lua");
	HW_CHECK(!at_exists(p), "huewire_palette.lua not deleted");
	it_cpath(p, sizeof(p), "nvim/colors/huewire.lua");
	HW_CHECK(!at_exists(p), "colors/huewire.lua not deleted");
	it_cache_path(p, sizeof(p), "huewire/nvim-stamp");
	HW_CHECK(!at_exists(p), "nvim-stamp not deleted");
	it_cache_path(p, sizeof(p), "huewire/scheme.json");
	HW_CHECK(!at_exists(p), "scheme.json not deleted");
	it_cache_path(p, sizeof(p), "huewire");
	HW_CHECK(!at_exists(p), "empty cache/huewire folder not pruned");
	hw_session_end();
}

/* B6: scheme.json stays while any app still has a record, and is deleted
** once the last record is dropped */
static void	test_kept_while_record_remains(void)
{
	t_tlog		tl;
	t_record	rec;
	char		scheme[PATH_MAX_LEN];
	char		kde_prev[PATH_MAX_LEN];
	char		cache_dir[PATH_MAX_LEN];
	char		rec_path[PATH_MAX_LEN];

	hw_session_begin();
	snprintf(rec_path, sizeof(rec_path), "%s", getenv("HUEWIRE_RECORD"));
	at_fake_path(NULL, 0, NULL, 0);
	at_write_config("targets = [\"tmux\", \"kde\"]\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");

	it_cache_path(kde_prev, sizeof(kde_prev), "huewire/kde-previous-scheme");
	it_write(kde_prev, "Breeze\n", 7);
	it_cache_path(scheme, sizeof(scheme), "huewire/scheme.json");
	it_write(scheme, "{\"single\": {}}\n", 15);

	/* kde fails with missing plasma-apply-colorscheme: tmux drops, kde stays */
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_NOT_FOUND,
		"expected ERR_NOT_FOUND when kde tool missing");
	HW_CHECK(record_load("tmux", &rec) == ERR_OK && rec.count == 0,
		"tmux record should be dropped");
	HW_CHECK(record_load("kde", &rec) == ERR_OK && rec.count == 1,
		"kde record should remain");
	HW_CHECK(at_exists(scheme),
		"scheme.json must stay while kde still has a record");

	/* now kde succeeds (with HUEWIRE_RECORD): no record left -> deleted */
	setenv("HUEWIRE_RECORD", rec_path, 1);
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "second uninstall failed");
	HW_CHECK(record_load("kde", &rec) == ERR_OK && rec.count == 0,
		"kde record should be dropped");
	HW_CHECK(!at_exists(scheme),
		"scheme.json must be deleted once no record is left");
	it_cache_path(cache_dir, sizeof(cache_dir), "huewire");
	HW_CHECK(!at_exists(cache_dir), "empty cache/huewire folder not pruned");
	hw_session_end();
}

int	main(void)
{
	test_deletes_generated_and_scheme_json();
	test_kept_while_record_remains();
	return (hw_done());
}
