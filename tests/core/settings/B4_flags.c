/* B4: flags: spicetify's |-separated list; add puts the flag last when it
** isn't there; add twice == once; remove(add(x)) == x.
** core/settings/CONTRACT.md */
#include "settings_test.h"

static void	b4_add(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("", NULL, NULL, "f");
	st_flags(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "f", "empty"), "B4 add to empty: the flag");
	in = st_in("a", NULL, NULL, "f");
	st_flags(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "a|f", "a"), "B4 add to a: a|f");
	in = st_in("a|b", NULL, NULL, "f");
	st_flags(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "a|b|f", "ab"), "B4 add to a|b: a|b|f");
	in = st_in("a|f|b", NULL, NULL, "f");
	st_flags(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "a|f|b", "there"),
		"B4 already there: unchanged");
	in = st_in("ff|a", NULL, NULL, "f");
	st_flags(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "ff|a|f", "word"),
		"B4 a longer flag with the same start isn't it");
}

static void	b4_remove(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("a|f|b", NULL, NULL, "f");
	st_flags(&r, &in, false);
	HW_CHECK(st_is(&r, ERR_OK, "a|b", "mid"), "B4 remove from the middle");
	in = st_in("f|a", NULL, NULL, "f");
	st_flags(&r, &in, false);
	HW_CHECK(st_is(&r, ERR_OK, "a", "first"), "B4 remove the first");
	in = st_in("a|f", NULL, NULL, "f");
	st_flags(&r, &in, false);
	HW_CHECK(st_is(&r, ERR_OK, "a", "last"), "B4 remove the last");
	in = st_in("f", NULL, NULL, "f");
	st_flags(&r, &in, false);
	HW_CHECK(st_is(&r, ERR_OK, "", "only"), "B4 remove the only one");
	in = st_in("a|b", NULL, NULL, "f");
	st_flags(&r, &in, false);
	HW_CHECK(st_is(&r, ERR_OK, "a|b", "absent"), "B4 absent: unchanged");
}

static void	b4_idempotent_and_reversible(void)
{
	t_st			once;
	t_st			twice;
	t_st			back;
	t_setting_in	in;
	const char		*x[] = {"", "a", "a|b", "a|b\n", "a|b\r\n", "\n"};
	size_t			i;

	for (i = 0; i < sizeof(x) / sizeof(*x); i++)
	{
		in = st_in(x[i], NULL, NULL, "f");
		st_flags(&once, &in, true);
		in = st_in(once.buf, NULL, NULL, "f");
		st_flags(&twice, &in, true);
		HW_CHECK(st_is(&twice, ERR_OK, once.buf, "twice"),
			"B4 add twice == once");
		st_flags(&back, &in, false);
		HW_CHECK(st_is(&back, ERR_OK, x[i], "back"),
			"B4 remove(add(x)) == x");
	}
}

int	main(void)
{
	b4_add();
	b4_remove();
	b4_idempotent_and_reversible();
	return (hw_done());
}
