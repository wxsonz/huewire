/* B6: a names buffer that can't hold the list gives ERR_NO_SPACE; one
** that just holds it gives ERR_OK. sys/library/CONTRACT.md */
#include "library_test.h"

/* the list into a buffer of cap bytes: want_err; a full one keeps its
** text NUL-terminated within cap */
static void	into(size_t cap, t_err want_err)
{
	char		buf[64];
	char		msg[256];
	t_text		t;
	uint32_t	n;
	t_err		err;

	t = text_init(buf, cap);
	n = 0;
	err = library_list(&t, &n);
	snprintf(msg, sizeof(msg), "buffer of %zu bytes: library_list got %s, "
		"want %s", cap, lt_err(err), lt_err(want_err));
	HW_CHECK(err == want_err, msg);
	snprintf(msg, sizeof(msg), "buffer of %zu bytes: text overran (len %zu)",
		cap, t.len);
	HW_CHECK(t.len < cap && buf[t.len] == '\0', msg);
}

int	main(void)
{
	lt_session();
	lt_file(LT_CONFIG, "alpha");
	lt_file(LT_DATA, "beta");
	lt_file(LT_DIRS1, "gamma");
	/* "alpha\0beta\0gamma\0" is 17 bytes, and text needs one more */
	into(18, ERR_OK);
	into(17, ERR_NO_SPACE);
	into(12, ERR_NO_SPACE);
	into(1, ERR_NO_SPACE);
	return (hw_done());
}
