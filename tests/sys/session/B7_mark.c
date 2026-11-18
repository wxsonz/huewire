/* B7: mark i FAV: marks_load has it in fav and entry i's mark is FAV;
** HIDE: HIDDEN, gone at the next open; i out of range: ERR_BAD_INPUT. */
#include "session_test.h"
#include "sys/marks/marks.h"

static int	in_list(const char (*list)[NAME_MAX_LEN], uint32_t n,
				const char *name)
{
	uint32_t	i;

	for (i = 0; i < n; i++)
	{
		if (strcmp(list[i], name) == 0)
			return (1);
	}
	return (0);
}

int	main(void)
{
	char		root[ST_ROOT];
	char		dirs[ST_PATH];
	char		path[ST_PATH];
	char		name[NAME_MAX_LEN];
	t_session	s;
	t_tlog		t;
	t_marks		*m;
	uint32_t	n;

	hw_session_begin();
	snprintf(root, sizeof(root), "%s/b7", g_hw_session);
	st_init_root(root);
	snprintf(dirs, sizeof(dirs), "%s/share", root);
	st_set_env(root, dirs);
	snprintf(path, sizeof(path), "%s/share/ghostty/themes/alpha", root);
	st_write_file(path,
		"background = #121418\nforeground = #e0e0e0\npalette = 4=#4080c0\n");
	snprintf(path, sizeof(path), "%s/share/ghostty/themes/beta", root);
	st_write_file(path,
		"background = #181412\nforeground = #e0e0e0\npalette = 4=#c08040\n");
	m = malloc(sizeof(*m));
	HW_CHECK(m != NULL, "malloc marks");

	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open");
	n = s.browse.count;
	HW_CHECK(n == 2, "two themes listed");

	/* 1. FAV: in marks' fav, entry's mark is FAV */
	snprintf(name, sizeof(name), "%s", s.browse.entry[1].item.name);
	HW_CHECK(session_mark(&s, 1, MARK_OP_FAV) == ERR_OK, "mark FAV");
	HW_CHECK(marks_load(m) == ERR_OK, "marks_load after FAV");
	HW_CHECK(in_list(m->fav, m->nfav, name), "marks_load has it in fav");
	HW_CHECK(s.browse.entry[1].mark == MARK_FAV, "entry mark is FAV");
	HW_CHECK(s.browse.count == n, "order and count stay");
	HW_CHECK(strcmp(s.browse.entry[1].item.name, name) == 0, "order stays");

	/* 2. UNFAV: out of fav again */
	HW_CHECK(session_mark(&s, 1, MARK_OP_UNFAV) == ERR_OK, "mark UNFAV");
	HW_CHECK(marks_load(m) == ERR_OK, "marks_load after UNFAV");
	HW_CHECK(!in_list(m->fav, m->nfav, name), "not in fav");
	HW_CHECK(s.browse.entry[1].mark != MARK_FAV, "entry mark not FAV");

	/* 3. HIDE: HIDDEN now, gone at the next open */
	HW_CHECK(session_mark(&s, 0, MARK_OP_HIDE) == ERR_OK, "mark HIDE");
	HW_CHECK(s.browse.entry[0].mark == MARK_HIDDEN, "entry mark is HIDDEN");
	HW_CHECK(s.browse.count == n, "list unchanged until next open");
	session_close(&s);
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "reopen");
	HW_CHECK(s.browse.count == n - 1, "hidden theme gone at next open");

	/* 4. out of range: ERR_BAD_INPUT, nothing written */
	HW_CHECK(session_mark(&s, s.browse.count, MARK_OP_FAV) == ERR_BAD_INPUT,
		"count is out of range");
	HW_CHECK(session_mark(&s, UINT32_MAX, MARK_OP_HIDE) == ERR_BAD_INPUT,
		"UINT32_MAX is out of range");
	HW_CHECK(marks_load(m) == ERR_OK, "marks_load at end");
	HW_CHECK(m->nfav == 0, "no fav added by out of range");
	session_close(&s);
	free(m);
	return (hw_done());
}
