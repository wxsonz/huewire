/* B4: a name of NAME_MAX_LEN bytes or more: ERR_BAD_INPUT (load and save);
** save with count 0 or over 2: ERR_BAD_INPUT, nothing written.
** sys/state/CONTRACT.md */
#include "state_test.h"

int	main(void)
{
	t_choice	c;
	t_choice	got;
	char		file[2 * NAME_MAX_LEN];
	char		buf[1024];
	t_err		err;

	hw_session_begin();
	/* the longest name that fits: NAME_MAX_LEN - 1 bytes */
	c = st_long(NAME_MAX_LEN - 1);
	HW_CHECK(state_save(&c) == ERR_OK, "a 255 byte name: save failed");
	st_same("a 255 byte name", &c);
	/* load: 256 bytes or more */
	snprintf(file, sizeof(file), "theme %*s\n", NAME_MAX_LEN, "");
	memset(file + 6, 'y', NAME_MAX_LEN);
	st_put(file, 6 + NAME_MAX_LEN + 1);
	st_loads("a 256 byte name on load", &got, ERR_BAD_INPUT);
	st_clear();
	/* save: a name with no end, a long second name, no name, a newline */
	c = st_long(NAME_MAX_LEN);
	err = state_save(&c);
	HW_CHECK(err == ERR_BAD_INPUT, "a 256 byte name: save not BAD_INPUT");
	c = st_choice(2, "ok", NULL);
	memset(c.name[1], 'z', NAME_MAX_LEN);
	err = state_save(&c);
	HW_CHECK(err == ERR_BAD_INPUT, "a long dark name: save not BAD_INPUT");
	c = st_choice(1, "", NULL);
	HW_CHECK(state_save(&c) == ERR_BAD_INPUT, "empty name saved");
	c = st_choice(1, "a\nb", NULL);
	HW_CHECK(state_save(&c) == ERR_BAD_INPUT, "name with a newline saved");
	c = st_choice(0, "a", "b");
	HW_CHECK(state_save(&c) == ERR_BAD_INPUT, "count 0 saved");
	c = st_choice(3, "a", "b");
	HW_CHECK(state_save(&c) == ERR_BAD_INPUT, "count 3 saved");
	HW_CHECK(st_read(buf, sizeof(buf)) < 0, "a refused save wrote a file");
	return (hw_done());
}
