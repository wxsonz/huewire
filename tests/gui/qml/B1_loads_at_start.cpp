/* B1: Main.qml loads with no warning; the current row is startIndex.
** gui/qml/CONTRACT.md */
#include "qml_test.h"

int	main(int argc, char **argv)
{
	QGuiApplication	app(argc, argv);
	QTemporaryDir	tmp;
	QString			dir = tmp.path();
	QStringList		names;

	qt_themes(dir);
	names = qt_names(dir);
	/* saved: the third row, so "startIndex" is not just row 0 */
	qt_root(dir, "b1", names[2]);
	qInstallMessageHandler(qt_count_warnings);
	{
		QtWindow	w;

		BT_CHECK(w.window != nullptr, "the root is a window");
		BT_CHECK(w.session.startIndex() == 2, "the session starts at 2");
		BT_CHECK(w.current() == 2, "the current row is startIndex");
		/* loading previews nothing: no outside call, no file */
		BT_CHECK(!QFile::exists(qgetenv("HUEWIRE_RECORD")),
			"loading calls nothing");
		BT_CHECK(w.session.status() == "4 themes", "status shows the count");
	}
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
