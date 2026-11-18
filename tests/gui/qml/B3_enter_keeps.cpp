/* B3: Down then Enter: the state names that theme; the app quits.
** gui/qml/CONTRACT.md */
#include "qml_test.h"

static void	commit(const t_session *s, uint32_t i, t_apply_log *log)
{
	BT_CHECK(session_commit(s, i, log) == ERR_OK, "direct commit");
}

int	main(int argc, char **argv)
{
	QGuiApplication	app(argc, argv);
	QTemporaryDir	tmp;
	QString			dir = tmp.path();
	QStringList		names;
	t_snap			want;

	qInstallMessageHandler(qt_count_warnings);
	qt_themes(dir);
	names = qt_names(dir);
	want = qt_direct(dir, "d-commit", names[0], 1, commit);
	QString	root = qt_root(dir, "b3", names[0]);
	{
		QtWindow	w;

		w.key(Qt::Key_Down);
		w.key(Qt::Key_Return);
		/* the out is under way: not quit yet, and keys are ignored */
		BT_CHECK(w.quit.count() == 0, "the app waits for the out");
		w.key(Qt::Key_Up);
		BT_CHECK(w.current() == 1, "a key during the out is ignored");
		BT_CHECK(w.quit_seen(10000), "the app quits after the out");
		BT_CHECK(QString::fromUtf8(bt_read(root + "/state/huewire/state"))
			== "theme " + names[1] + "\n", "the state names that theme");
		BT_CHECK(qt_equal(qt_files(qt_snapshot(root)), qt_files(want)),
			"the files are `huewire set`'s");
		/* nothing is previewed after the keep: the settled timer is off */
		QTest::qWait(600);
		BT_CHECK(qt_equal(qt_files(qt_snapshot(root)), qt_files(want)),
			"nothing written after the keep");
		BT_CHECK(w.quit.count() == 1, "it quits once");
	}
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
