/* B11 (B7): a config config_load refuses: apply_paths returns its error,
** lists nothing, and writes nothing. */
#include "apply_test.h"
#include "core/text/text.h"

int	main(void)
{
	t_schemes	s;
	char		buf[1024];
	t_text		paths;
	t_config	c;
	char		ebuf[AT_ERR_CAP];
	t_text		e;
	t_err		want;
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	at_write_config("accent = \"purple\"\n");
	e = text_init(ebuf, sizeof(ebuf));
	want = config_load(&c, &e);
	HW_CHECK(want != ERR_OK, "config_load does not refuse the test's config");
	s = at_pair(1, 2);
	paths = text_init(buf, sizeof(buf));
	HW_CHECK(apply_paths(at_tmux(), &s, &paths) == want,
		"apply_paths does not return config_load's error");
	HW_CHECK(paths.len == 0, "paths is not empty");
	at_path(path, sizeof(path), "huewire.conf");
	HW_CHECK(!at_exists(path), "a file was written");
	return (hw_done());
}
