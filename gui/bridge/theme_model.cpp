/* gui/bridge/theme_model.cpp: a t_browse as a list model: one row per
** entry, in browse order. gui/bridge/CONTRACT.md */
#include "theme_model.h"

#include <QColor>
#include <QVariantList>

static QColor	color_of(t_rgb c)
{
	return (QColor(c.r, c.g, c.b));
}

ThemeModel::ThemeModel(const t_browse *browse, QObject *parent)
	: QAbstractListModel(parent), m_browse(browse)
{
}

int	ThemeModel::rowCount(const QModelIndex &parent) const
{
	if (parent.isValid())
		return (0);
	return (int(m_browse->count));
}

QVariant	ThemeModel::data(const QModelIndex &index, int role) const
{
	const t_entry	*e;
	QVariantList	ansi;
	QString			group;

	/* 1. the row must exist: Qt may ask for any index */
	if (!index.isValid() || index.row() < 0
		|| index.row() >= int(m_browse->count))
		return (QVariant());
	e = &m_browse->entry[index.row()];
	/* 2. one role of that entry, converted to a Qt type */
	switch (role)
	{
	case NameRole:
		return (QString::fromUtf8(e->item.name));
	case BackgroundRole:
		return (color_of(e->item.bg));
	case ForegroundRole:
		return (color_of(e->fg));
	case AnsiRole:
		for (int i = 0; i < ANSI_COUNT; i++)
			ansi.append(color_of(e->ansi[i]));
		return (ansi);
	case DarkRole:
		return (e->item.is_dark);
	case GroupRole:
		group = QString(e->item.is_dark ? "dark" : "light") + " "
			+ QString::fromUtf8(catalog_tint_name(e->item.tint));
		return (group);
	}
	return (QVariant());
}

QHash<int, QByteArray>	ThemeModel::roleNames() const
{
	return (QHash<int, QByteArray>{
		{NameRole, "name"},
		{BackgroundRole, "background"},
		{ForegroundRole, "foreground"},
		{AnsiRole, "ansi"},
		{DarkRole, "dark"},
		{GroupRole, "group"}
	});
}
