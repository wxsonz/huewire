/* B6 (vesktop): apply_target_named("vesktop") is TARGET_VESKTOP; the
** first run writes <config>/vesktop/themes/huewire.theme.css and runs
** nothing (Vencord watches its themes folder); the second is up to date;
** apply_paths lists that one file. */
#include "apply_test.h"
#include "core/text/text.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		tl;
	t_target	t;
	char		want[PATH_MAX_LEN];
	char		line[PATH_MAX_LEN + 16];
	char		pbuf[PATH_MAX_LEN * 2];
	t_text		paths;

	hw_session_begin();
	t = at_named("vesktop", TARGET_VESKTOP);
	HW_CHECK(strcmp(apply_target_name(t), "vesktop") == 0, "the name back");
	snprintf(want, sizeof(want), "%s/vesktop/themes/huewire.theme.css",
		getenv("XDG_CONFIG_HOME"));
	s = at_single(3);
	at_log_init(&tl);
	HW_CHECK(apply_run(t, &s, &tl.log) == ERR_OK, "first run: ERR_OK");
	snprintf(line, sizeof(line), "wrote %s\n", want);
	HW_CHECK(strcmp(tl.out, line) == 0, "first run: one wrote line, no ran");
	HW_CHECK(at_exists(want), "the theme is on disk");
	at_log_init(&tl);
	HW_CHECK(apply_run(t, &s, &tl.log) == ERR_OK
		&& strcmp(tl.out, "up to date\n") == 0, "second run: up to date");
	paths = text_init(pbuf, sizeof(pbuf));
	HW_CHECK(apply_paths(t, &s, &paths) == ERR_OK
		&& strcmp(pbuf, want) == 0 && paths.len == strlen(want) + 1,
		"apply_paths: that one file");
	return (hw_done());
}
