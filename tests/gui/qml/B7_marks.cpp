/* B7: F toggles favourite (star shows, huewire marks lists it; F again:
** gone); H hides (row dims, current row moves on, gone at next open);
** favourites section first and recent badge. gui/qml/CONTRACT.md */
#include "qml_test.h"

#include <QProcess>
#include <QQuickItem>

static QString	huewire_marks(void)
{
	QString		bin;
	QProcess	p;

	bin = qEnvironmentVariable("HUEWIRE");
	BT_CHECK(!bin.isEmpty(), "HUEWIRE env is set");
	p.start(bin, {"marks"});
	BT_CHECK(p.waitForFinished(5000), "huewire marks finishes");
	BT_CHECK(p.exitCode() == 0, "huewire marks exits 0");
	return (QString::fromUtf8(p.readAllStandardOutput()));
}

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

static QQuickItem	*row_child(QtWindow &w, int row, const char *name)
{
	QQuickItem	*r;
	QQuickItem	*c;

	r = find_item(w.window->contentItem(), QString("row-%1").arg(row));
	BT_CHECK(r != nullptr, "row delegate exists");
	if (r == nullptr)
		return (nullptr);
	c = find_item(r, name);
	BT_CHECK(c != nullptr, "row child exists");
	return (c);
}

static void	test_fav_and_hide(const QString &tmp, const QStringList &names)
{
	QQuickItem	*star;
	QQuickItem	*card;

	qt_root(tmp, "b7-a", names[0]);
	{
		QtWindow	w;

		star = row_child(w, 0, "star");
		card = row_child(w, 0, "card");
		if (star == nullptr || card == nullptr)
			return ;
		BT_CHECK(w.current() == 0, "starts at row 0");
		BT_CHECK(!star->property("visible").toBool(), "no star at start");
		BT_CHECK(card->property("opacity").toReal() > 0.9,
			"card not dimmed at start");

		/* 1. F: star shows, huewire marks lists it */
		w.key(Qt::Key_F);
		BT_CHECK(bt_until([&] { return (star->property("visible").toBool()); },
			5000), "F shows the star");
		BT_CHECK(huewire_marks().contains("fav " + names[0] + "\n"),
			"huewire marks lists fav");

		/* 2. F again: star gone, removed from marks */
		w.key(Qt::Key_F);
		BT_CHECK(bt_until([&] { return (!star->property("visible").toBool()); },
			5000), "F again hides the star");
		BT_CHECK(!huewire_marks().contains(names[0]),
			"huewire marks no longer lists it");

		/* 3. H: row dims, current row moves on */
		w.key(Qt::Key_H);
		BT_CHECK(w.current() == 1, "H moves current row to next");
		BT_CHECK(bt_until([&] { return (card->property("opacity").toReal()
			< 0.5); }, 5000), "H dims the row");
		BT_CHECK(huewire_marks().contains("hidden " + names[0] + "\n"),
			"huewire marks lists hidden");
	}
	/* 4. next open: hidden theme is gone */
	{
		QtWindow	w2;

		BT_CHECK(w2.session.count() == 3, "hidden theme gone at next open");
	}
}

static void	test_sections_and_recent(const QString &tmp, const QStringList &names)
{
	t_marks		*m;
	int			rec_idx;
	QQuickItem	*star;
	QQuickItem	*recent;

	qt_root(tmp, "b7-b", names[1]);
	m = static_cast<t_marks *>(std::calloc(1, sizeof(*m)));
	BT_CHECK(m != nullptr, "calloc marks");
	BT_CHECK(marks_apply(m, MARK_OP_FAV, names[3].toUtf8().constData())
		== ERR_OK, "seed fav");
	BT_CHECK(marks_seen(m, names[1].toUtf8().constData()) == ERR_OK,
		"seed recent");
	BT_CHECK(marks_save(m) == ERR_OK, "save marks");
	std::free(m);

	QtWindow	w;

	BT_CHECK(w.themes->data(w.themes->index(0),
		ThemeModel::NameRole).toString() == names[3], "favourite moved first");
	BT_CHECK(w.themes->data(w.themes->index(0), ThemeModel::GroupRole)
		.toString() == "favourites", "favourites section first");
	star = row_child(w, 0, "star");
	BT_CHECK(star != nullptr && star->property("visible").toBool(),
		"star visible on favourite row");

	rec_idx = int(browse_find(w.session.browse(),
		names[1].toUtf8().constData()));
	BT_CHECK(rec_idx > 0 && rec_idx < w.session.count(),
		"recent row in catalog place");
	recent = row_child(w, rec_idx, "recent");
	BT_CHECK(recent != nullptr && recent->property("visible").toBool(),
		"recent badge visible on recent row");
}

int	main(int argc, char **argv)
{
	QGuiApplication	app(argc, argv);
	QTemporaryDir	tmp;
	QStringList		names;

	qInstallMessageHandler(qt_count_warnings);
	qt_themes(tmp.path());
	names = qt_names(tmp.path());
	test_fav_and_hide(tmp.path(), names);
	test_sections_and_recent(tmp.path(), names);
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
