/* B4: Down, Down, Esc: the start theme's files back; state unchanged.
** gui/qml/CONTRACT.md */
#include "qml_test.h"

static void	cancel(const t_session *s, uint32_t, t_apply_log *log)
{
	BT_CHECK(session_cancel(s, log) == ERR_OK, "direct cancel");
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
	want = qt_direct(dir, "d-cancel", names[0], 0, cancel);
	QString	root = qt_root(dir, "b4", names[0]);
	{
		QtWindow	w;

		w.key(Qt::Key_Down);
		w.key(Qt::Key_Down);
		BT_CHECK(w.current() == 2, "two Downs: row 2");
		w.key(Qt::Key_Escape);
		/* the out is under way: not quit yet, and keys are ignored */
		BT_CHECK(w.quit.count() == 0, "the app waits for the out");
		w.key(Qt::Key_Up);
		BT_CHECK(w.current() == 2, "a key during the out is ignored");
		BT_CHECK(w.quit_seen(10000), "the app quits after the out");
		BT_CHECK(qt_equal(qt_files(qt_snapshot(root)), qt_files(want)),
			"the start theme's files are back");
		BT_CHECK(QString::fromUtf8(bt_read(root + "/state/huewire/state"))
			== "theme " + names[0] + "\n", "the state is unchanged");
		/* the settled timer is off: nothing comes after the cancel */
		QTest::qWait(600);
		BT_CHECK(qt_equal(qt_files(qt_snapshot(root)), qt_files(want)),
			"nothing written after the cancel");
	}
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
