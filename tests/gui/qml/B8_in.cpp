/* B8: the in: each card's arrivalRank is 0 for the current card, then 1 =
** above, 2 = below, 3 = two above...; cards enter the highest rank first,
** the current card last, every one through the current card's slot; the
** panel grows with the stack (starts one row tall, never shrinks by more
** than a bounce); at the end every card is at x 0.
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

/* what the spec says a card's rank is, from its distance to the current */
static int	rank_of(int row, int current)
{
	if (row == current)
		return (0);
	if (row < current)
		return (2 * (current - row) - 1);
	return (2 * (row - current));
}

int	main(int argc, char **argv)
{
	QGuiApplication	app(argc, argv);
	QTemporaryDir	tmp;
	QStringList		names;

	qInstallMessageHandler(qt_count_warnings);
	qt_themes(tmp.path());
	names = qt_names(tmp.path());
	qt_root(tmp.path(), "b8", names[1]);
	{
		QtWindow		w(false);
		QQuickItem		*content = w.window->contentItem();
		QQuickItem		*panel;
		QElapsedTimer	clock;
		qreal			height = 0;
		bool			shrank = false;
		bool			keyed = false;
		qint64			start[4] = {-1, -1, -1, -1};
		qreal			entry_y[4] = {0, 0, 0, 0};
		qreal			slot_y = -1;
		qreal			slot_at[4] = {0, 0, 0, 0};
		qreal			first_height = -1;

		clock.start();
		/* 1. watch the in from its start, a sample every 5 ms */
		while (!w.window->property("entered").toBool()
			&& clock.elapsed() < 5000)
		{
			panel = find_item(content, "panel");
			if (panel != nullptr && panel->isVisible())
			{
				if (first_height < 0)
					first_height = panel->height();
				if (panel->height() < height - 20)
					shrank = true;
				height = panel->height();
			}
			if (find_item(content, "row-1") != nullptr)
				slot_y = find_item(content, "row-1")->y();
			for (int i = 0; i < 4; i++)
			{
				QQuickItem	*row = find_item(content,
					QString("row-%1").arg(i));

				if (row != nullptr && start[i] < 0
					&& row->x() < w.window->width() - 1)
				{
					start[i] = clock.elapsed();
					entry_y[i] = row->y()
						+ row->property("simY").toReal();
					slot_at[i] = slot_y;
				}
			}
			/* keys during the in are ignored */
			if (!keyed && height > 0
				&& !w.window->property("entered").toBool())
			{
				w.key(Qt::Key_Down);
				keyed = true;
				BT_CHECK(w.current() == 1,
					"a Down during the in moves nothing");
			}
			QTest::qWait(5);
		}
		BT_CHECK(w.window->property("entered").toBool(),
			"the in ends: entered");
		BT_CHECK(keyed, "a key was sent during the in");
		/* 2. the ranks follow the spec, and the cards started in order */
		for (int i = 0; i < 4; i++)
		{
			QQuickItem	*row = find_item(content, QString("row-%1").arg(i));

			BT_CHECK(row != nullptr, "the row exists");
			if (row == nullptr)
				continue ;
			BT_CHECK(row->property("arrivalRank").toInt()
				== rank_of(i, 1), "arrivalRank: 0, 1 above, 2 below...");
			BT_CHECK(row->x() == 0, "at the end every card is at x 0");
			BT_CHECK(start[i] >= 0, "every card slid in");
			BT_CHECK(qAbs(entry_y[i] - slot_at[i]) < 12,
				"every card enters through the current card's slot");
		}
		for (int a = 0; a < 4; a++)
			for (int b = 0; b < 4; b++)
				if (rank_of(a, 1) > rank_of(b, 1))
					BT_CHECK(start[a] <= start[b],
						"a higher rank enters no later");
		/* 3. the panel starts one row tall and only grows */
		BT_CHECK(!shrank, "the panel never shrinks by more than a bounce");
		BT_CHECK(first_height > 0 && first_height < 100,
			"the panel starts about one row tall");
		BT_CHECK(height > 4 * 56, "the panel ends tall");
		/* 4. keys work once the in is over */
		w.key(Qt::Key_Down);
		BT_CHECK(w.current() == 2, "Down works after the in");
	}
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
