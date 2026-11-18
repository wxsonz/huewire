/* B2: Down writes the next theme's live files (as `huewire preview`);
** 400 ms later its settled ones; three fast Downs: the last theme's
** files. gui/qml/CONTRACT.md */
#include "qml_test.h"

static void	live(const t_session *s, uint32_t i, t_apply_log *log)
{
	BT_CHECK(session_preview(s, i, TIER_LIVE, log) == ERR_OK, "live");
}

static void	settled(const t_session *s, uint32_t i, t_apply_log *log)
{
	live(s, i, log);
	BT_CHECK(session_preview(s, i, TIER_SETTLED, log) == ERR_OK, "settled");
}

static void	one_down(const QString &dir, const QStringList &names)
{
	t_snap			want_live, want_settled;
	QElapsedTimer	t;

	want_live = qt_direct(dir, "d-live", names[0], 1, live);
	want_settled = qt_direct(dir, "d-settled", names[0], 1, settled);
	QString	root = qt_root(dir, "one", names[0]);
	QtWindow	w;

	BT_CHECK(w.current() == 0, "opens on row 0");
	t.start();
	w.key(Qt::Key_Down);
	BT_CHECK(w.current() == 1, "Down moves to row 1");
	BT_CHECK(bt_until([&] { return (qt_snapshot(root) == want_live); }, 10000),
		"the live files of the next theme");
	BT_CHECK(bt_until([&] { return (qt_snapshot(root) == want_settled); },
		10000), "then its settled files");
	BT_CHECK(t.elapsed() >= 390, "the settled files wait for 400 ms");
	BT_CHECK(w.quit.count() == 0, "Down does not quit");
}

static void	three_downs(const QString &dir, const QStringList &names)
{
	t_snap	want;

	want = qt_direct(dir, "d-three", names[0], 3, settled);
	QString	root = qt_root(dir, "three", names[0]);
	QtWindow	w;

	w.key(Qt::Key_Down);
	w.key(Qt::Key_Down);
	w.key(Qt::Key_Down);
	BT_CHECK(w.current() == 3, "three Downs: row 3");
	BT_CHECK(bt_until([&] { return (qt_files(qt_snapshot(root)) ==
		qt_files(want)); }, 10000), "the last theme's files");
	/* more Downs at the end stay on the last row */
	w.key(Qt::Key_Down);
	BT_CHECK(w.current() == 3, "Down at the end stays");
}

int	main(int argc, char **argv)
{
	QGuiApplication	app(argc, argv);
	QTemporaryDir	tmp;
	QStringList		names;

	qInstallMessageHandler(qt_count_warnings);
	qt_themes(tmp.path());
	names = qt_names(tmp.path());
	one_down(tmp.path(), names);
	three_downs(tmp.path(), names);
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
