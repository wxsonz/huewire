/* B2: preview, commit and cancel through Session write what sys/session's
** do (the HUEWIRE_RECORD lines and files); finished(true) after commit;
** the state file only after commit. gui/bridge/CONTRACT.md */
#include "bridge_test.h"

#define TARGETS "\"ghostty\", \"tmux\", \"mako\", \"nvim\", \"kde\", \"yazi\""

typedef std::function<void(Session &, int)>		t_bridge;
typedef std::function<void(const t_session *, uint32_t, t_apply_log *)>
	t_direct;

static QString	g_share;

/* a root with the config and "alpha-start" saved */
static void	make_root(const QString &root)
{
	bt_env(root, g_share);
	bt_config(root, TARGETS, "alpha-start");
}

static QString	state_of(const QString &root)
{
	return (QString::fromUtf8(bt_read(root + "/state/huewire/state")));
}

/* one scenario through Session in root a, through sys/session in root b;
** wait is the call that ends it: commit and cancel have a finished */
static void	scenario(const QString &tmp, const char *label,
					const t_bridge &bridge, const t_direct &direct,
					bool finishes)
{
	QString		a = tmp + "/a-" + label;
	QString		b = tmp + "/b-" + label;
	t_session	ds;
	BtLog		log;
	int			idx;

	make_root(a);
	make_root(b);
	/* 1. through the bridge */
	bt_env(a, g_share);
	{
		Session			s;
		QSignalSpy		fin(&s, &Session::finished);

		BT_CHECK(s.open() == ERR_OK, "Session::open");
		idx = int(browse_find(s.browse(), "beta-target"));
		BT_CHECK(idx < s.count(), "beta-target is listed");
		bridge(s, idx);
		if (finishes)
		{
			BT_CHECK(fin.wait(10000), "finished arrives");
			BT_CHECK(fin.count() == 1 && fin.at(0).at(0).toBool(),
				"finished(true)");
		}
		/* the destructor waits for the worker: every call has run */
	}
	/* 2. the same through sys/session */
	bt_env(b, g_share);
	BT_CHECK(session_open(&ds, &log.log) == ERR_OK, "session_open");
	direct(&ds, uint32_t(idx), &log.log);
	session_close(&ds);
	/* 3. the same files, bytes and record lines */
	bt_same(bt_snapshot(a), bt_snapshot(b), label);
	if (std::strcmp(label, "commit") == 0)
		BT_CHECK(state_of(a) == "theme beta-target\n", "state is beta-target");
	else
		BT_CHECK(state_of(a) == "theme alpha-start\n", "state unchanged");
}

int	main(int argc, char **argv)
{
	QCoreApplication	app(argc, argv);
	QTemporaryDir		tmp;
	QString				root = tmp.path();

	g_share = root + "/share";
	bt_theme(g_share, "alpha-start", "#101418", "#d8dee9", "#4c78a8");
	bt_theme(g_share, "beta-target", "#1c1814", "#e8e0d8", "#59a14f");
	bt_theme(g_share, "gamma-other", "#f4f4f0", "#202020", "#2050a0");

	scenario(root, "preview-live",
		[](Session &s, int i) { s.preview(i, false); },
		[](const t_session *s, uint32_t i, t_apply_log *log)
		{ BT_CHECK(session_preview(s, i, TIER_LIVE, log) == ERR_OK,
			"direct preview"); }, false);
	scenario(root, "preview-settled",
		[](Session &s, int i) { s.preview(i, true); },
		[](const t_session *s, uint32_t i, t_apply_log *log)
		{ BT_CHECK(session_preview(s, i, TIER_SETTLED, log) == ERR_OK,
			"direct settled preview"); }, false);
	scenario(root, "commit",
		[](Session &s, int i) { s.preview(i, false); s.commit(i); },
		[](const t_session *s, uint32_t i, t_apply_log *log)
		{ BT_CHECK(session_commit(s, i, log) == ERR_OK, "direct commit"); },
		true);
	/* a cancel drops a waiting preview: let the preview run first */
	scenario(root, "cancel",
		[](Session &s, int i)
		{
			s.preview(i, false);
			BT_CHECK(bt_until([]{ return (QFile::exists(
				qgetenv("HUEWIRE_RECORD"))); }, 10000), "preview started");
			s.cancel();
		},
		[](const t_session *s, uint32_t i, t_apply_log *log)
		{
			BT_CHECK(session_preview(s, i, TIER_LIVE, log) == ERR_OK,
				"direct preview");
			BT_CHECK(session_cancel(s, log) == ERR_OK, "direct cancel");
		}, true);

	/* a call that fails: its first error line is the status, and the
	** commit still ends with finished(false) and saves nothing */
	{
		QString		r = root + "/bad";
		Session		s;
		QSignalSpy	fin(&s, &Session::finished);
		QSignalSpy	chg(&s, &Session::statusChanged);

		make_root(r);
		BT_CHECK(s.open() == ERR_OK, "open for the bad call");
		BT_CHECK(s.status() == QString::number(s.count()) + " themes",
			"status after open is the count");
		s.commit(s.count() + 5);
		BT_CHECK(fin.wait(10000), "finished after a bad commit");
		BT_CHECK(fin.count() == 1 && !fin.at(0).at(0).toBool(),
			"finished(false)");
		BT_CHECK(s.status().contains("out of range"),
			"status is the error line");
		BT_CHECK(!chg.isEmpty(), "statusChanged");
		BT_CHECK(state_of(r) == "theme alpha-start\n", "nothing saved");
	}
	return (bt_done());
}
