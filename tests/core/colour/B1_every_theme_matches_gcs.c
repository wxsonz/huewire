/* B1: for every colour of every theme in $HW_THEMES and every pair the
** scheme builder mixes, each function returns what gcs returns: colours
** byte-identical, doubles bit-identical. One batch through gcs_ref.py. */
#include "colour_ref.h"
#include <dirent.h>

#define MAX_COLOURS 128
#define STEPS 100

/* the roles scheme.build mixes from (gcs's JSON keys) */
enum e_key { K_BG, K_FG, K_RED, K_GREEN, K_YELLOW, K_BLUE, K_MAGENTA,
	K_CYAN, K_COUNT };
static const char	*g_key[K_COUNT] = {"bg", "fg", "red", "green", "yellow",
	"blue", "magenta", "cyan"};

typedef struct s_side
{
	t_rgb	key[K_COUNT];
	bool	has[K_COUNT];
	t_rgb	col[MAX_COLOURS];
	size_t	ncol;
}	t_side_cols;

static size_t	g_sides;

static int	is_hex6(const char *s, size_t n)
{
	size_t	i;

	if (n != 7 || s[0] != '#')
		return (0);
	for (i = 1; i < 7; i++)
		if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f')
				|| (s[i] >= 'A' && s[i] <= 'F')))
			return (0);
	return (1);
}

static t_rgb	hex6(const char *s)
{
	return (ref_rgb((unsigned)strtoul(s + 1, NULL, 16)));
}

static void	add_colour(t_side_cols *sd, t_rgb c)
{
	size_t	i;

	for (i = 0; i < sd->ncol; i++)
		if (ref_eq(sd->col[i], c))
			return ;
	if (sd->ncol < MAX_COLOURS)
		sd->col[sd->ncol++] = c;
}

/* every call for one side of one theme */
static void	side_calls(t_batch *b, const t_side_cols *sd)
{
	char	up[8];
	size_t	i;
	size_t	j;
	int		k;
	t_rgb	bg;
	t_rgb	m;
	double	t;

	if (!sd->has[K_BG] || !sd->has[K_FG])
	{
		fprintf(stderr, "B1: a side without bg or fg\n");
		g_hw_failed++;
		return ;
	}
	g_sides++;
	bg = sd->key[K_BG];
	for (i = 0; i < sd->ncol; i++)
	{
		t_rgb	c = sd->col[i];

		ref_to_oklab(b, c);
		ref_to_oklch(b, c);
		ref_from_oklab(b, colour_to_oklab(c));
		ref_from_oklch(b, colour_to_oklch(c));
		ref_lightness(b, c);
		ref_luminance(b, c);
		ref_norm(b, ref_c(up, c));
		for (j = 1; j < 7; j++)
			if (up[j] >= 'a')
				up[j] = (char)(up[j] - 'a' + 'A');
		ref_norm(b, up);
		ref_distance(b, c, bg);
		ref_contrast(b, c, bg);
		ref_contrast(b, bg, c);
		ref_ensure(b, c, bg, 3.0);
		ref_ensure(b, c, bg, 4.5);
	}
	/* the mixes: surface0-2, overlay, subtle, muted (bg..fg), orange
	** (red..yellow), *_bg and sel_bg (bg..a colour), at every t = k/100 */
	for (k = 0; k <= STEPS; k++)
	{
		t = k / (double)STEPS;
		ref_mix(b, bg, sd->key[K_FG], t);
		m = colour_mix(bg, sd->key[K_FG], t);
		ref_ensure(b, m, bg, 3.0);
		ref_ensure(b, m, bg, 4.5);
		if (sd->has[K_RED] && sd->has[K_YELLOW])
			ref_mix(b, sd->key[K_RED], sd->key[K_YELLOW], t);
		for (j = K_RED; j < K_COUNT; j++)
			if (sd->has[j])
				ref_mix(b, bg, sd->key[j], t);
	}
}

/* reads one gcs scheme JSON: each object one level down is a side */
static void	theme_calls(t_batch *b, const char *path)
{
	static char	text[1 << 16];
	t_side_cols	sd;
	FILE		*f;
	size_t		n;
	size_t		i;
	int			depth;
	const char	*key;
	size_t		keylen;
	const char	*s;
	size_t		slen;
	size_t		k;

	f = fopen(path, "rb");
	if (f == NULL)
	{
		perror(path);
		g_hw_failed++;
		return ;
	}
	n = fread(text, 1, sizeof(text) - 1, f);
	fclose(f);
	text[n] = '\0';
	depth = 0;
	key = NULL;
	keylen = 0;
	memset(&sd, 0, sizeof(sd));
	for (i = 0; i < n; i++)
	{
		if (text[i] == '{' || text[i] == '[')
		{
			depth++;
			key = NULL;
		}
		else if (text[i] == '}' || text[i] == ']')
		{
			if (text[i] == '}' && depth == 2)
			{
				side_calls(b, &sd);
				memset(&sd, 0, sizeof(sd));
			}
			depth--;
			key = NULL;
		}
		else if (text[i] == ',')
			key = NULL;
		else if (text[i] == '"')
		{
			s = text + i + 1;
			for (i++; i < n && text[i] != '"'; i++)
				if (text[i] == '\\')
					i++;
			slen = (size_t)(text + i - s);
			if (depth >= 2 && is_hex6(s, slen))
			{
				add_colour(&sd, hex6(s));
				for (k = 0; key && depth == 2 && k < K_COUNT; k++)
					if (strlen(g_key[k]) == keylen
						&& memcmp(g_key[k], key, keylen) == 0)
					{
						sd.key[k] = hex6(s);
						sd.has[k] = true;
					}
			}
			else if (depth == 2 && key == NULL)
			{
				key = s;
				keylen = slen;
			}
		}
	}
}

static int	cmp_str(const void *a, const void *b)
{
	return (strcmp(*(char *const *)a, *(char *const *)b));
}

int	main(void)
{
	char			cmd[PATH_MAX_LEN * 2];
	char			dir[PATH_MAX_LEN];
	char			path[PATH_MAX_LEN * 2];
	char			*names[4096];
	size_t			count;
	size_t			i;
	FILE			*p;
	DIR				*d;
	struct dirent	*e;
	t_batch			b;

	ref_need_gcs();
	if (getenv("HW_REF") == NULL)
		hw_skip("HW_REF is not set");
	hw_session_begin();
	snprintf(cmd, sizeof(cmd), "'%s' -I '%s/gcs_ref.py' schemes blue",
		getenv("PYTHON3"), getenv("HW_TESTLIB"));
	p = popen(cmd, "r");
	if (p == NULL || fgets(dir, sizeof(dir), p) == NULL || pclose(p) != 0)
	{
		fprintf(stderr, "B1: gcs_ref.py schemes blue failed\n");
		return (1);
	}
	dir[strcspn(dir, "\n")] = '\0';
	d = opendir(dir);
	if (d == NULL)
	{
		perror(dir);
		return (1);
	}
	count = 0;
	while ((e = readdir(d)) != NULL && count < 4096)
	{
		i = strlen(e->d_name);
		if (e->d_name[0] != '.' && i > 5 && strcmp(e->d_name + i - 5, ".json") == 0)
			names[count++] = strdup(e->d_name);
	}
	closedir(d);
	qsort(names, count, sizeof(*names), cmp_str);
	HW_CHECK(count > 0, "gcs wrote no scheme files");
	memset(&b, 0, sizeof(b));
	for (i = 0; i < count; i++)
	{
		snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
		theme_calls(&b, path);
		free(names[i]);
	}
	fprintf(stderr, "B1: %zu themes, %zu sides\n", count, g_sides);
	HW_CHECK(ref_run(&b, "B1") == 0, "some answers differ from gcs");
	return (hw_done());
}
