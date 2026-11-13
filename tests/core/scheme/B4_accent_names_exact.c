/* B4: scheme_accent("Green"), ("grene"), ("") and ("orange") are false;
** the six exact lower-case names are true and set their accent.
** core/scheme/CONTRACT.md */
#include "scheme_test.h"

static const char	*g_bad[] = {
	"Green", "grene", "", "orange", "GREEN", "Blue", "blu", "bluex",
	" blue", "blue ", "blue\n", "re", "redd", "magneta", "cyan\t", "accent"
};

int	main(void)
{
	t_accent	out;
	char		msg[96];
	size_t		i;
	int			a;

	hw_session_begin();
	for (a = 0; a < ACCENT_COUNT; a++)
	{
		out = (t_accent)((a + 1) % ACCENT_COUNT);
		snprintf(msg, sizeof(msg), "B4 scheme_accent(\"%s\") is true and"
			" sets accent %d (core/scheme not built?)", g_st_accent[a], a);
		HW_CHECK(scheme_accent(g_st_accent[a], &out) && out == (t_accent)a,
			msg);
	}
	for (i = 0; i < sizeof(g_bad) / sizeof(g_bad[0]); i++)
	{
		snprintf(msg, sizeof(msg), "B4 scheme_accent(\"%s\") is false",
			g_bad[i]);
		HW_CHECK(!scheme_accent(g_bad[i], &out), msg);
	}
	return (hw_done());
}
