/* B5: mark(i, "fav"): marked(i), row i's mark is fav, huewire marks lists
** it; hide: the row's mark is hidden; ThemeModel's mark role and group
** (favourites first; group stays until next open). gui/bridge/CONTRACT.md */
#include "bridge_test.h"

#include <QProcess>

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

static void	seed_marks(const QString &fav, const QString &recent)
{
	t_marks	*m;

	m = static_cast<t_marks *>(std::calloc(1, sizeof(*m)));
	BT_CHECK(m != nullptr, "calloc marks");
	BT_CHECK(marks_apply(m, MARK_OP_FAV, fav.toUtf8().constData()) == ERR_OK,
		"seed fav");
	BT_CHECK(marks_seen(m, recent.toUtf8().constData()) == ERR_OK,
		"seed recent");
	BT_CHECK(marks_save(m) == ERR_OK, "save seeded marks");
	std::free(m);
}

int	main(int argc, char **argv)
{
	QCoreApplication	app(argc, argv);
	QTemporaryDir		tmp;
	QString				root;
	QString				share;
	QElapsedTimer		timer;
	int					fav_i;
	int					rec_i;
	int					plain_i;
	QString				plain_name;
	QString				plain_group;

	root = tmp.path() + "/root";
	share = tmp.path() + "/share";
	bt_theme(share, "alpha-one", "#101418", "#d8dee9", "#4c78a8");
	bt_theme(share, "beta-two", "#1c1814", "#e8e0d8", "#59a14f");
	bt_theme(share, "gamma-three", "#f4f4f0", "#202020", "#2050a0");
	bt_theme(share, "delta-four", "#201020", "#f0e0f0", "#a050a0");
	bt_env(root, share);
	bt_config(root, "\"tmux\"", "");
	seed_marks("delta-four", "gamma-three");

	{
		Session		s;

		BT_CHECK(s.open() == ERR_OK, "Session::open");
		ThemeModel	m(s.browse());
		QObject::connect(&s, &Session::marked, &m, &ThemeModel::markChanged);
		QSignalSpy	marked(&s, &Session::marked);
		QSignalSpy	changed(&m, &ThemeModel::dataChanged);
		QSignalSpy	fin(&s, &Session::finished);
		QSignalSpy	chg_status(&s, &Session::statusChanged);

		BT_CHECK(m.roleNames().values().contains("mark"), "mark role name");
		fav_i = int(browse_find(s.browse(), "delta-four"));
		rec_i = int(browse_find(s.browse(), "gamma-three"));
		plain_i = int(browse_find(s.browse(), "alpha-one"));
		BT_CHECK(fav_i == 0, "favourite is first");
		BT_CHECK(m.data(m.index(fav_i), ThemeModel::MarkRole).toString()
			== "fav", "fav mark role");
		BT_CHECK(m.data(m.index(fav_i), ThemeModel::GroupRole).toString()
			== "favourites", "fav group is favourites");
		BT_CHECK(m.data(m.index(rec_i), ThemeModel::MarkRole).toString()
			== "recent", "recent mark role");
		BT_CHECK(m.data(m.index(rec_i), ThemeModel::GroupRole).toString()
			!= "recent", "recent stays in its catalog group");
		BT_CHECK(m.data(m.index(plain_i), ThemeModel::MarkRole).toString()
			== "", "unmarked mark role is empty");

		plain_name = m.data(m.index(plain_i),
			ThemeModel::NameRole).toString();
		plain_group = m.data(m.index(plain_i),
			ThemeModel::GroupRole).toString();

		/* 1. fav: marked(i), mark is fav, group stays, huewire marks lists it */
		timer.start();
		s.mark(plain_i, "fav");
		BT_CHECK(timer.nsecsElapsed() < 16 * 1000 * 1000,
			"mark does not block GUI thread");
		BT_CHECK(marked.wait(5000), "marked signal arrives");
		BT_CHECK(marked.count() == 1 && marked.at(0).at(0).toInt() == plain_i,
			"marked(i)");
		BT_CHECK(fin.count() == 0, "mark does not emit finished");
		BT_CHECK(changed.count() == 1
			&& changed.at(0).at(0).toModelIndex().row() == plain_i,
			"dataChanged for row i");
		BT_CHECK(m.data(m.index(plain_i), ThemeModel::MarkRole).toString()
			== "fav", "row i mark is fav");
		BT_CHECK(m.data(m.index(plain_i), ThemeModel::GroupRole).toString()
			== plain_group, "group stays until next open");
		BT_CHECK(huewire_marks().contains("fav " + plain_name + "\n"),
			"huewire marks lists it");

		/* 2. unfav: mark is empty again */
		marked.clear();
		s.mark(plain_i, "unfav");
		BT_CHECK(marked.wait(5000), "marked arrives after unfav");
		BT_CHECK(m.data(m.index(plain_i), ThemeModel::MarkRole).toString()
			== "", "row i mark cleared");
		BT_CHECK(!huewire_marks().contains(plain_name),
			"huewire marks no longer lists it");

		/* 3. hide then unhide, then hide again for next open */
		marked.clear();
		s.mark(plain_i, "hide");
		BT_CHECK(marked.wait(5000), "marked arrives after hide");
		BT_CHECK(m.data(m.index(plain_i), ThemeModel::MarkRole).toString()
			== "hidden", "row i mark is hidden");
		BT_CHECK(huewire_marks().contains("hidden " + plain_name + "\n"),
			"huewire marks lists hidden");

		marked.clear();
		s.mark(plain_i, "unhide");
		BT_CHECK(marked.wait(5000), "marked arrives after unhide");
		BT_CHECK(m.data(m.index(plain_i), ThemeModel::MarkRole).toString()
			== "", "row i unhidden");

		marked.clear();
		s.mark(plain_i, "hide");
		BT_CHECK(marked.wait(5000), "marked arrives before reopen");

		/* 4. bad index and bad op set status without emitting marked */
		marked.clear();
		chg_status.clear();
		s.mark(s.count() + 5, "fav");
		BT_CHECK(chg_status.wait(5000), "statusChanged on bad index");
		BT_CHECK(s.status().contains("out of range"), "out of range status");
		BT_CHECK(marked.count() == 0 && fin.count() == 0,
			"no marked or finished on error");

		chg_status.clear();
		s.mark(0, "bogus");
		BT_CHECK(chg_status.count() == 1 && !s.status().isEmpty(),
			"status set on bogus op");
		BT_CHECK(marked.count() == 0, "no marked on bogus op");
	}

	/* 5. next open drops hidden and keeps fav group */
	{
		Session	s2;

		BT_CHECK(s2.open() == ERR_OK, "reopen");
		BT_CHECK(s2.count() == 3, "hidden theme gone at next open");
		BT_CHECK(browse_find(s2.browse(), plain_name.toUtf8().constData())
			== uint32_t(s2.count()), "hidden theme not listed");
	}
	return (bt_done());
}
