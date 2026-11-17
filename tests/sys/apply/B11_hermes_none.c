/* B11: hermes lists no path (its files are the user's skins), whatever
** the config holds, and reads and writes nothing. */
#include "hermes_test.h"
#include "core/text/text.h"

int	main(void)
{
	static const char *const	names[2] = {"alpha", "beta"};
	t_config					c;
	t_schemes					s;
	char						buf[1024];
	t_text						paths;
	char						path[PATH_MAX_LEN];

	hw_session_begin();
	ah_config(&c, 2, names, "");
	s = at_pair(1, 2);
	paths = text_init(buf, sizeof(buf));
	HW_CHECK(apply_paths(at_hermes(), &s, &paths) == ERR_OK,
		"apply_paths is not ERR_OK");
	HW_CHECK(paths.len == 0, "paths is not empty");
	ah_skin_path(path, sizeof(path), 0, "alpha");
	HW_CHECK(!at_exists(path), "a skin was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
