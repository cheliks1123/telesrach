/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include <QtCore/QDateTime>
#include <QtCore/QString>

#include <vector>

class HistoryItem;

namespace Data {

struct DeletedEntry {
	QString chat;
	QString author;
	QString text;
	QDateTime date;
	QDateTime deletedAt;
};

void RememberDeleted(not_null<HistoryItem*> item);

[[nodiscard]] std::vector<DeletedEntry> LoadDeleted(int limit);

} // namespace Data
