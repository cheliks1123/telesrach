/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "data/data_deleted_archive.h"

#include "base/unixtime.h"
#include "data/data_peer.h"
#include "history/history.h"
#include "history/history_item.h"
#include "settings.h"

#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>

namespace Data {
namespace {

[[nodiscard]] QString ArchivePath() {
	return cWorkingDir() + u"deleted_messages.jsonl"_q;
}

} // namespace

void RememberDeleted(not_null<HistoryItem*> item) {
	auto text = item->originalText().text;
	if (text.isEmpty() && item->media()) {
		text = u"[вложение]"_q;
	}
	auto object = QJsonObject();
	object.insert(u"chat"_q, item->history()->peer->name());
	object.insert(u"author"_q, item->from()->name());
	object.insert(u"text"_q, text);
	object.insert(u"date"_q, double(item->date()));
	object.insert(u"deleted"_q, double(base::unixtime::now()));
	object.insert(u"peer"_q, QString::number(item->history()->peer->id.value));
	object.insert(u"msg"_q, QString::number(item->id.bare));

	auto file = QFile(ArchivePath());
	if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) {
		return;
	}
	file.write(QJsonDocument(object).toJson(QJsonDocument::Compact));
	file.write("\n");
}

std::vector<DeletedEntry> LoadDeleted(int limit) {
	auto result = std::vector<DeletedEntry>();
	auto file = QFile(ArchivePath());
	if (!file.open(QIODevice::ReadOnly)) {
		return result;
	}
	const auto lines = file.readAll().split('\n');
	for (auto i = int(lines.size()); i > 0; --i) {
		if (int(result.size()) >= limit) {
			break;
		}
		const auto &line = lines[i - 1];
		if (line.isEmpty()) {
			continue;
		}
		const auto object = QJsonDocument::fromJson(line).object();
		if (object.isEmpty()) {
			continue;
		}
		result.push_back({
			.chat = object.value(u"chat"_q).toString(),
			.author = object.value(u"author"_q).toString(),
			.text = object.value(u"text"_q).toString(),
			.date = QDateTime::fromSecsSinceEpoch(
				qint64(object.value(u"date"_q).toDouble())),
			.deletedAt = QDateTime::fromSecsSinceEpoch(
				qint64(object.value(u"deleted"_q).toDouble())),
		});
	}
	return result;
}

} // namespace Data
