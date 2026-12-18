/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "settings/sections/settings_plugins_store.h"

#include "lang/lang_keys.h"
#include "plugins/plugins_manager.h"
#include "settings/settings_common.h"
#include "settings/settings_common_session.h"
#include "ui/toast/toast.h"
#include "ui/ui_utility.h"
#include "ui/vertical_list.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"

#include "rpl/variable.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSaveFile>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>

#include "styles/style_layers.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"

namespace Settings {
namespace {

const auto kCatalogUrl = u"https://api.github.com/repos/slimedayu-crypto/"
	"telesrach-plugins/contents/plugins-sdk/plugins"_q;
const auto kFilesPrefix = u"https://raw.githubusercontent.com/"
	"slimedayu-crypto/telesrach-plugins/"_q;

rpl::event_stream<> Installs;

struct Entry {
	QString file;
	QString url;
};

[[nodiscard]] QString Describe(const QByteArray &content) {
	const auto lines = QString::fromUtf8(content).split('\n');
	auto inDocstring = false;
	for (const auto &raw : lines) {
		auto line = raw.trimmed();
		if (!inDocstring && (line.isEmpty() || line.startsWith(u"#!"_q))) {
			continue;
		}
		if (inDocstring) {
			// Take the first line of a docstring.
		} else if (line.startsWith(u"\"\"\""_q)) {
			line = line.mid(3).trimmed();
			inDocstring = true;
		} else if (line.startsWith('#')) {
			line = line.mid(1).trimmed();
		} else if (line.startsWith(u"//"_q)) {
			line = line.mid(2).trimmed();
		} else {
			break;
		}
		if (line.endsWith(u"\"\"\""_q)) {
			line.chop(3);
			line = line.trimmed();
		}
		if (!line.isEmpty()) {
			return line.left(200);
		}
	}
	return QString();
}

[[nodiscard]] QString StateLabel(const QString &file) {
	return QFile::exists(Plugins::Folder() + u"/"_q + file)
		? u"Установлено"_q
		: u"Установить"_q;
}

void Fetch(
		not_null<QNetworkAccessManager*> network,
		not_null<QObject*> context,
		const QString &url,
		Fn<void(std::optional<QByteArray>)> done) {
	auto request = QNetworkRequest(QUrl(url));
	request.setHeader(QNetworkRequest::UserAgentHeader, u"Telesrach"_q);
	const auto reply = network->get(request);
	QObject::connect(reply, &QNetworkReply::finished, context, [=] {
		reply->deleteLater();
		done((reply->error() == QNetworkReply::NoError)
			? std::make_optional(reply->readAll())
			: std::nullopt);
	});
}

class PluginsStore final : public Section<PluginsStore> {
public:
	PluginsStore(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();
	void addEntry(const Entry &entry);
	void install(
		const Entry &entry,
		not_null<rpl::variable<QString>*> state);

	const std::unique_ptr<QNetworkAccessManager> _network;
	Ui::VerticalLayout *_list = nullptr;
	Ui::FlatLabel *_status = nullptr;

};

PluginsStore::PluginsStore(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller)
, _network(std::make_unique<QNetworkAccessManager>()) {
	setupContent();
}

rpl::producer<QString> PluginsStore::title() {
	return rpl::single(u"Магазин плагинов"_q);
}

void PluginsStore::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	Ui::AddSkip(content);
	content->add(
		object_ptr<Ui::FlatLabel>(
			content,
			u"Плагины получают доступ к вашему аккаунту. Устанавливайте "
			u"только то, чему доверяете. Новый плагин выключен, пока вы "
			u"его не включите."_q,
			st::boxLabel),
		st::boxRowPadding);
	Ui::AddSkip(content);
	_status = content->add(
		object_ptr<Ui::FlatLabel>(
			content,
			u"Загрузка каталога..."_q,
			st::boxLabel),
		st::boxRowPadding);
	Ui::AddSkip(content);
	Ui::AddDivider(content);
	_list = content->add(object_ptr<Ui::VerticalLayout>(content));
	Ui::ResizeFitChild(this, content);

	Fetch(_network.get(), this, kCatalogUrl, [=](
			std::optional<QByteArray> data) {
		auto count = 0;
		for (const auto &value : QJsonDocument::fromJson(
				data.value_or(QByteArray())).array()) {
			const auto object = value.toObject();
			const auto file = object.value(u"name"_q).toString();
			const auto url = object.value(u"download_url"_q).toString();
			if ((!file.endsWith(u".py"_q) && !file.endsWith(u".js"_q))
				|| file.contains('/')
				|| file.contains('\\')
				|| !url.startsWith(kFilesPrefix)) {
				continue;
			}
			addEntry({ .file = file, .url = url });
			++count;
		}
		_status->setText(count
			? (u"Доступно плагинов: "_q + QString::number(count))
			: u"Не удалось загрузить каталог"_q);
	});
}

void PluginsStore::addEntry(const Entry &entry) {
	const auto state = _list->lifetime().make_state<
		rpl::variable<QString>
	>(StateLabel(entry.file));
	Ui::AddSkip(_list);
	const auto button = AddButtonWithLabel(
		_list,
		rpl::single(QFileInfo(entry.file).completeBaseName()),
		state->value(),
		st::settingsButtonNoIcon);
	button->setClickedCallback([=] {
		install(entry, state);
	});
	const auto description = _list->add(
		object_ptr<Ui::FlatLabel>(
			_list,
			u"Загрузка описания..."_q,
			st::boxLabel),
		st::boxRowPadding);
	Ui::AddSkip(_list);
	Ui::AddDivider(_list);

	Fetch(_network.get(), this, entry.url, [=](
			std::optional<QByteArray> content) {
		const auto text = Describe(content.value_or(QByteArray()));
		description->setText(text.isEmpty()
			? (entry.file + u" — без описания"_q)
			: text);
	});
}

void PluginsStore::install(
		const Entry &entry,
		not_null<rpl::variable<QString>*> state) {
	*state = u"Загрузка..."_q;
	Fetch(_network.get(), this, entry.url, [=](
			std::optional<QByteArray> content) {
		QDir().mkpath(Plugins::Folder());
		auto target = QSaveFile(Plugins::Folder() + u"/"_q + entry.file);
		if (!content
			|| !target.open(QIODevice::WriteOnly)
			|| (target.write(*content) != content->size())
			|| !target.commit()) {
			*state = u"Повторить"_q;
			Ui::Toast::Show(u"Не удалось установить плагин"_q);
			return;
		}
		*state = u"Установлено"_q;
		Plugins::Reload();
		Installs.fire({});
		Ui::Toast::Show(u"Плагин установлен: "_q + entry.file);
	});
}

} // namespace

Type PluginsStoreId() {
	return PluginsStore::Id();
}

rpl::producer<> PluginInstalls() {
	return Installs.events();
}

} // namespace Settings
