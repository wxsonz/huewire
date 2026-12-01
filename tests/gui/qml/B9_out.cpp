/* B9: the out, the in reversed: cards leave in rank order (the current
** first, through the hole); the panel never grows by more than a bounce;
** the app quits only once the out is over and session.finished came.
** gui/qml/CONTRACT.md, "The motion" */
#include "qml_test.h"

#include <QQuickItem>

static QQuickItem	*find_item(QQuickItem *root, const QString &name)
{
	if (root == nullptr)
		return (nullptr);
	if (root->objectName() == name)
		return (root);
	for (QQuickItem *child : root->childItems())
	{
		QQuickItem	*found = find_item(child, name);

		if (found != nullptr)
			return (found);
	}
	return (nullptr);
}

int	main(int argc, char **argv)
{
	QGuiApplication	app(argc, argv);
	QTemporaryDir	tmp;
	QStringList		names;

	qInstallMessageHandler(qt_count_warnings);
	qt_themes(tmp.path());
	names = qt_names(tmp.path());
	qt_root(tmp.path(), "b9", names[1]);
	{
		QtWindow		w;
		QQuickItem		*content = w.window->contentItem();
		QSignalSpy		finished(&w.session, &Session::finished);
		QElapsedTimer	clock;
		qint64			left[4] = {-1, -1, -1, -1};
		int				rank[4];
		qreal			height;
		bool			grew = false;
		bool			all_out = true;
		bool			keyed = false;

		for (int i = 0; i < 4; i++)
			rank[i] = find_item(content, QString("row-%1").arg(i))
				->property("arrivalRank").toInt();
		height = find_item(content, "panel")->height();
		w.key(Qt::Key_Escape);
		clock.start();
		/* 1. watch the out, a sample every 5 ms, until the app quits */
		while (w.quit.count() == 0 && clock.elapsed() < 10000)
		{
			QQuickItem	*panel = find_item(content, "panel");

			if (panel != nullptr && panel->isVisible())
			{
				if (panel->height() > height + 20)
					grew = true;
				height = panel->height();
			}
			for (int i = 0; i < 4; i++)
				if (left[i] < 0 && find_item(content,
					QString("row-%1").arg(i))->x() > w.window->width() / 2)
					left[i] = clock.elapsed();
			/* keys during the out are ignored */
			if (!keyed)
			{
				w.key(Qt::Key_Down);
				keyed = true;
				BT_CHECK(w.current() == 1, "a Down during the out is ignored");
			}
			QTest::qWait(5);
		}
		BT_CHECK(w.quit.count() == 1, "the app quits, once");
		/* 2. it quit after both: the cards are out and finished came */
		for (int i = 0; i < 4; i++)
			if (find_item(content, QString("row-%1").arg(i))->x()
				< w.window->width() - 1)
				all_out = false;
		BT_CHECK(all_out, "the app quit only after every card had left");
		BT_CHECK(finished.count() == 1, "the app quit after session.finished");
		/* 3. the current card leaves first, the panel never grows */
		for (int a = 0; a < 4; a++)
		{
			BT_CHECK(left[a] >= 0, "every card slid out");
			for (int b = 0; b < 4; b++)
				if (rank[a] < rank[b])
					BT_CHECK(left[a] <= left[b],
						"a lower rank leaves no later");
		}
		BT_CHECK(!grew, "the panel never grows by more than a bounce");
	}
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
