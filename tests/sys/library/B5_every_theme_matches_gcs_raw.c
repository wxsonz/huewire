/* B5: for each theme in $HW_THEMES, with XDG_DATA_DIRS=/usr/share and
** empty config and data homes, library_load gives gcs's raw theme
** (gcs_ref.py raw <theme>), source included. sys/library/CONTRACT.md */
#include "library_test.h"
#include "../../../core/text/text.h"
#include <dirent.h>
#include <sys/wait.h>

#define OUT_CAP 65536
#define SHOW_MAX 5

static const char	*g_slot_key[SLOT_COUNT] = {"bg", "fg", "cursor",
	"cursor_text", "sel_bg", "sel_fg"};

/* Python's json.dumps string, ensure_ascii (names here are ASCII; other
** bytes come out as \u00XX, which then won't match: a failure, not a
** silent pass) */
static void	put_str(t_text *t, const char *s)
{
	char	esc[8];

	text_put(t, "\"");
	for (; *s != '\0'; s++)
	{
		if (*s == '"' || *s == '\\')
		{
			esc[0] = '\\';
			esc[1] = *s;
			esc[2] = '\0';
			text_put(t, esc);
		}
		else if (*s == '\n')
			text_put(t, "\\n");
		else if (*s == '\t')
			text_put(t, "\\t");
		else if (*s == '\r')
			text_put(t, "\\r");
		else if ((unsigned char)*s < 0x20 || (unsigned char)*s >= 0x7f)
			text_putf(t, "\\u%04x", (unsigned char)*s);
		else
			text_putn(t, s, 1);
	}
	text_put(t, "\"");
}

static void	put_rgb(t_text *t, t_rgb c)
{
	text_putf(t, "\"#%02x%02x%02x\"", c.r, c.g, c.b);
}

/* out as gcs's raw dict, json.dumps(sort_keys=True); the ansi keys are
** ints in gcs, so they sort as numbers */
static void	raw_json(t_text *t, const t_raw *out)
{
	static const int	ansi_order[ANSI_COUNT] = {0, 1, 2, 3, 4, 5, 6, 7,
		8, 9, 10, 11, 12, 13, 14, 15};
	static const int	slot_order[SLOT_COUNT] = {SLOT_BG, SLOT_CURSOR,
		SLOT_CURSOR_TEXT, SLOT_FG, SLOT_SEL_BG, SLOT_SEL_FG};
	const char			*sep;
	int					i;

	text_put(t, "{\"ansi\": {");
	sep = "";
	for (i = 0; i < ANSI_COUNT; i++)
	{
		if (!out->has_ansi[ansi_order[i]])
			continue ;
		text_putf(t, "%s\"%d\": ", sep, ansi_order[i]);
		put_rgb(t, out->ansi[ansi_order[i]]);
		sep = ", ";
	}
	text_put(t, "}");
	for (i = 0; i < SLOT_COUNT; i++)
	{
		if (!out->has_slot[slot_order[i]])
			continue ;
		text_putf(t, ", \"%s\": ", g_slot_key[slot_order[i]]);
		put_rgb(t, out->slot[slot_order[i]]);
	}
	text_put(t, ", \"source\": ");
	put_str(t, out->source);
	text_put(t, ", \"theme_name\": ");
	put_str(t, out->name);
	text_put(t, "}");
}

/* runs python gcs_ref.py raw theme; its stdout (last newline dropped) in
** buf; returns its exit status, or -1 */
static int	gcs_raw(const char *python, const char *ref, const char *theme,
	char *buf, size_t cap)
{
	int		fd[2];
	pid_t	pid;
	size_t	len;
	ssize_t	n;
	int		status;

	if (pipe(fd) != 0)
		return (-1);
	pid = fork();
	if (pid < 0)
		return (-1);
	if (pid == 0)
	{
		dup2(fd[1], 1);
		close(fd[0]);
		close(fd[1]);
		execlp(python, python, "-I", ref, "raw", theme, (char *)NULL);
		_exit(127);
	}
	close(fd[1]);
	len = 0;
	while (len + 1 < cap && (n = read(fd[0], buf + len, cap - len - 1)) > 0)
		len += (size_t)n;
	close(fd[0]);
	buf[len] = '\0';
	if (len > 0 && buf[len - 1] == '\n')
		buf[len - 1] = '\0';
	if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
		return (-1);
	return (WEXITSTATUS(status));
}

/* HW_GCS made absolute before the session moves HOME (gcs_ref.py expands
** it with the session's HOME otherwise) */
static void	fix_gcs(void)
{
	char		dir[LT_PATH];
	const char	*gcs;
	struct stat	st;

	gcs = getenv("HW_GCS");
	if (gcs != NULL && gcs[0] == '~' && getenv("HOME") != NULL)
		snprintf(dir, sizeof(dir), "%s%s", getenv("HOME"), gcs + 1);
	else if (gcs != NULL && gcs[0] != '\0')
		snprintf(dir, sizeof(dir), "%s", gcs);
	else
		snprintf(dir, sizeof(dir), "%s/_dot/ghostty_colour_sync",
			getenv("HOME") ? getenv("HOME") : "");
	setenv("HW_GCS", dir, 1);
	snprintf(dir + strlen(dir), sizeof(dir) - strlen(dir), "/gcs");
	if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode))
		hw_skip("no gcs (HW_GCS)");
}

static int	check_theme(const char *python, const char *ref, const char *name,
	int *shown)
{
	static t_raw	out;
	static char		want[OUT_CAP];
	static char		got[OUT_CAP];
	t_text			t;
	t_err			err;
	int				status;

	status = gcs_raw(python, ref, name, want, sizeof(want));
	if (status == 77)
		hw_skip("gcs_ref.py skipped");
	memset(&out, 0, sizeof(out));
	err = library_load(name, &out);
	t = text_init(got, sizeof(got));
	if (err == ERR_OK)
		raw_json(&t, &out);
	if (status == 0 && err == ERR_OK && strcmp(got, want) == 0)
		return (1);
	if ((*shown)++ < SHOW_MAX)
	{
		fprintf(stderr, "theme \"%s\": library_load %s, gcs exit %d\n"
			"  got:  %s\n  want: %s\n", name, lt_err(err), status,
			err == ERR_OK ? got : "-", want);
	}
	return (0);
}

int	main(void)
{
	const char		*themes;
	const char		*python;
	char			ref[LT_PATH];
	DIR				*dir;
	struct dirent	*e;
	char			path[LT_PATH];
	struct stat		st;
	int				count;
	int				bad;
	int				shown;
	char			msg[128];

	themes = getenv("HW_THEMES");
	if (themes == NULL || themes[0] == '\0')
		themes = "/usr/share/ghostty/themes";
	python = getenv("PYTHON3");
	if (python == NULL || python[0] == '\0')
		python = "python3";
	if (getenv("HW_TESTLIB") == NULL)
	{
		fprintf(stderr, "HW_TESTLIB is not set\n");
		return (2);
	}
	snprintf(ref, sizeof(ref), "%s/gcs_ref.py", getenv("HW_TESTLIB"));
	fix_gcs();
	dir = opendir(themes);
	if (dir == NULL)
		hw_skip("no theme folder (HW_THEMES)");
	hw_session_begin();
	count = 0;
	bad = 0;
	shown = 0;
	while ((e = readdir(dir)) != NULL)
	{
		snprintf(path, sizeof(path), "%s/%s", themes, e->d_name);
		if (e->d_name[0] == '.' || stat(path, &st) != 0
			|| !S_ISREG(st.st_mode))
			continue ;
		count++;
		bad += !check_theme(python, ref, e->d_name, &shown);
	}
	closedir(dir);
	snprintf(msg, sizeof(msg), "%d of %d themes differ from gcs", bad, count);
	HW_CHECK(bad == 0, msg);
	HW_CHECK(count > 0, "no themes in HW_THEMES");
	return (hw_done());
}
