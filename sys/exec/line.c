/* sys/exec/line.c: the line exec_run records, for anyone who prints it.
** sys/exec/CONTRACT.md */
#include "exec.h"
#include "../../core/text/text.h"
#include <string.h>

/* besides A-Za-z0-9, the bytes an argument may hold without quotes */
static const char	SAFE_PUNCT[] = "_-./=:,@%+";

static bool	char_is_safe(char c)
{
	if (c >= 'A' && c <= 'Z')
		return (true);
	if (c >= 'a' && c <= 'z')
		return (true);
	if (c >= '0' && c <= '9')
		return (true);
	return (c != '\0' && strchr(SAFE_PUNCT, c) != NULL);
}

/* an empty argument is not safe: it must be written as '' */
static bool	arg_is_safe(const char *arg)
{
	size_t	i;

	if (arg[0] == '\0')
		return (false);
	for (i = 0; arg[i] != '\0'; i++)
	{
		if (!char_is_safe(arg[i]))
			return (false);
	}
	return (true);
}

/* appends arg as sh needs it: as is when safe, else in '...' */
static void	arg_put(t_text *out, const char *arg)
{
	size_t	i;

	if (arg_is_safe(arg))
	{
		text_put(out, arg);
		return ;
	}
	text_put(out, "'");
	for (i = 0; arg[i] != '\0'; i++)
	{
		if (arg[i] == '\'')
			text_put(out, "'\\''");
		else
			text_putn(out, &arg[i], 1);
	}
	text_put(out, "'");
}

t_err	exec_line(const char *const *argv, t_text *out)
{
	/* 1. nothing to print without a command */
	if (argv == NULL || argv[0] == NULL)
		return (ERR_BAD_INPUT);
	/* 2. the arguments, one space between them */
	size_t	i;

	for (i = 0; argv[i] != NULL; i++)
	{
		if (i > 0)
			text_put(out, " ");
		arg_put(out, argv[i]);
	}
	/* 3. whatever didn't fit is cut, and the text says so */
	if (out->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}
