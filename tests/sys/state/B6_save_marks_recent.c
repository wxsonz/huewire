/* B6: save X, then Y: marks' recent is Y, X; a pair adds both; a marks
** error is not returned. sys/state/CONTRACT.md */
#include "state_test.h"
#include "../../../sys/marks/marks.h"

static void	marks_put(const char *data, size_t len)
{
	char	path[1024];
	int		fd;

	snprintf(path, sizeof(path), "%s/huewire", getenv("XDG_STATE_HOME"));
	mkdir(path, 0755);
	snprintf(path, sizeof(path), "%s/huewire/marks",
		getenv("XDG_STATE_HOME"));
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0 || (len > 0 && write(fd, data, len) != (ssize_t)len))
	{
		perror("test setup: marks file");
		exit(2);
	}
	close(fd);
}

int	main(void)
{
	static t_marks	m;
	t_choice		c;

	hw_session_begin();
	/* 1. existing marks are kept; save X, then Y gives Y, X */
	memset(&m, 0, sizeof(m));
	HW_CHECK(marks_apply(&m, MARK_OP_FAV, "Fav") == ERR_OK, "fav setup");
	HW_CHECK(marks_save(&m) == ERR_OK, "marks_save setup");
	c = st_choice(1, "X", NULL);
	HW_CHECK(state_save(&c) == ERR_OK, "save X failed");
	c = st_choice(1, "Y", NULL);
	HW_CHECK(state_save(&c) == ERR_OK, "save Y failed");
	HW_CHECK(marks_load(&m) == ERR_OK, "marks_load after X, Y");
	HW_CHECK(m.nfav == 1 && strcmp(m.fav[0], "Fav") == 0,
		"existing fav lost");
	HW_CHECK(m.nrecent == 2
		&& strcmp(m.recent[0], "Y") == 0
		&& strcmp(m.recent[1], "X") == 0,
		"recent after X then Y is not Y, X");
	/* 2. saving a pair calls marks_seen light then dark, adding both */
	c = st_choice(2, "Dawn", "Dusk");
	HW_CHECK(state_save(&c) == ERR_OK, "save pair failed");
	HW_CHECK(marks_load(&m) == ERR_OK, "marks_load after pair");
	HW_CHECK(m.nrecent == 4
		&& strcmp(m.recent[0], "Dusk") == 0
		&& strcmp(m.recent[1], "Dawn") == 0
		&& strcmp(m.recent[2], "Y") == 0
		&& strcmp(m.recent[3], "X") == 0,
		"recent after pair is not Dusk, Dawn, Y, X");
	/* 3. a marks error is not returned, and state still saves */
	marks_put("bogus\n", 6);
	c = st_choice(1, "Z", NULL);
	HW_CHECK(state_save(&c) == ERR_OK,
		"state_save returned a marks error");
	st_same("state saved despite bad marks", &c);
	HW_CHECK(marks_load(&m) == ERR_BAD_INPUT,
		"bad marks file was overwritten");
	return (hw_done());
}
