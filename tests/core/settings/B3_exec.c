/* B3: exec: a flag after the program in each Exec= line; add twice ==
** once; remove(add(x)) == x. core/settings/CONTRACT.md */
#include "settings_test.h"

#define FLAG "--remote-debugging-port=9223"

static void	b3_each_shape(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("Exec=spotify %U\n", "x", "spotify", FLAG);
	in.key = "spotify";
	st_exec(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "Exec=spotify " FLAG " %U\n", "plain"),
		"B3 Exec=spotify %U");
	in = st_in("Exec=/usr/bin/spotify --uri=%u\n", NULL, "spotify", FLAG);
	st_exec(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "Exec=/usr/bin/spotify " FLAG " --uri=%u\n",
			"path"), "B3 a path ending /spotify is the program");
	in = st_in("[A]\nExec=spotify\nName=a\n[B]\nExec=spotify --x\n", NULL,
			"spotify", FLAG);
	st_exec(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "[A]\nExec=spotify " FLAG "\nName=a\n[B]\n"
			"Exec=spotify " FLAG " --x\n", "two"), "B3 every Exec line");
	in = st_in("Exec=env X=1 spotify\nTryExec=spotify\nExec=notspotify\n",
			NULL, "spotify", FLAG);
	st_exec(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, in.text, "env"),
		"B3 env X=1 spotify, TryExec and another program are kept");
}

static void	b3_idempotent_and_reversible(void)
{
	t_st			once;
	t_st			twice;
	t_st			back;
	t_setting_in	in;
	const char		*x[] = {"Exec=spotify %U\n", "Exec=spotify\n",
		"Exec=/usr/bin/spotify --uri=%u\nExec=spotify\n", "Exec=spotify",
		"Exec=spotify  --a  --b\r\nName=s\r\n", "Exec=env spotify\n", ""};
	size_t			i;

	for (i = 0; i < sizeof(x) / sizeof(*x); i++)
	{
		in = st_in(x[i], NULL, "spotify", FLAG);
		st_exec(&once, &in, true);
		in = st_in(once.buf, NULL, "spotify", FLAG);
		st_exec(&twice, &in, true);
		HW_CHECK(st_is(&twice, ERR_OK, once.buf, "twice"),
			"B3 add twice == once");
		st_exec(&back, &in, false);
		HW_CHECK(st_is(&back, ERR_OK, x[i], "back"),
			"B3 remove(add(x)) == x");
	}
}

static void	b3_remove_every_copy(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("Exec=spotify -a -a -b\nExec=spotify\n", NULL, "spotify", "-a");
	st_exec(&r, &in, false);
	HW_CHECK(st_is(&r, ERR_OK, "Exec=spotify -b\nExec=spotify\n", "all"),
		"B3 remove takes out every copy of the flag");
}

int	main(void)
{
	b3_each_shape();
	b3_idempotent_and_reversible();
	b3_remove_every_copy();
	return (hw_done());
}
