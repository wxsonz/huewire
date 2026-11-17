/* B6: uninstall deletes what sys/apply writes for the app (both single and
** pair names, even if a later apply was single) and then-empty folders named
** huewire*, without deleting non-huewire parent folders or user files. */
#include "install_test.h"

int	main(void)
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

	/* nvim: all 3 files + empty huewire cache folder */
	it_cpath(p, sizeof(p), "nvim/lua/huewire_palette.lua");
	HW_CHECK(!at_exists(p), "huewire_palette.lua not deleted");
	it_cpath(p, sizeof(p), "nvim/colors/huewire.lua");
	HW_CHECK(!at_exists(p), "colors/huewire.lua not deleted");
	it_cache_path(p, sizeof(p), "huewire/nvim-stamp");
	HW_CHECK(!at_exists(p), "nvim-stamp not deleted");
	it_cache_path(p, sizeof(p), "huewire");
	HW_CHECK(!at_exists(p), "empty cache/huewire folder not pruned");
	return (hw_done());
}
