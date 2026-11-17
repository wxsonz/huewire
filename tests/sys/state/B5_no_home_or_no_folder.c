/* B5: XDG_STATE_HOME unset and HOME unset: ERR_NOT_FOUND; a folder that
** can't be made: ERR_IO. sys/state/CONTRACT.md */
#include "state_test.h"

int	main(void)
{
	t_choice	c;
	t_choice	got;
	char		path[1024];
	char		blocker[1024];
	t_err		err;

	hw_session_begin();
	c = st_choice(1, "A", NULL);
	/* 1. no variable and no HOME: nowhere to look */
	snprintf(blocker, sizeof(blocker), "%s/blocker", g_hw_session);
	unsetenv("XDG_STATE_HOME");
	unsetenv("HOME");
	st_loads("no home, load", &got, ERR_NOT_FOUND);
	err = state_save(&c);
	HW_CHECK(err == ERR_NOT_FOUND, "no home: save not ERR_NOT_FOUND");
	/* 2. XDG_STATE_HOME is a file: huewire/ can't be made under it */
	path[0] = '\0';
	if (fopen(blocker, "w") == NULL)
		return (2);
	setenv("XDG_STATE_HOME", blocker, 1);
	err = state_save(&c);
	HW_CHECK(err == ERR_IO, "a file in the way: save not ERR_IO");
	/* 3. the state file is a folder: it can't be read */
	snprintf(path, sizeof(path), "%s/state", g_hw_session);
	setenv("XDG_STATE_HOME", path, 1);
	snprintf(path, sizeof(path), "%s/state/huewire/state", g_hw_session);
	if (system("mkdir -p \"$XDG_STATE_HOME/huewire/state\"") != 0)
		return (2);
	st_loads("a folder for a file", &got, ERR_IO);
	err = state_save(&c);
	HW_CHECK(err == ERR_IO, "a folder in the way: save not ERR_IO");
	return (hw_done());
}
