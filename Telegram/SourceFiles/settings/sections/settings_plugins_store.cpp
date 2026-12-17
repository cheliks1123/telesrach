/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "settings/sections/settings_plugins_store.h"

#include "lang/lang_keys.h"
#include "plugins/plugins_manager.h"
#include "ui/layers/generic_box.h"
#include "ui/toast/toast.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSaveFile>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>

#include "styles/style_layers.h"
#include "styles/style_settings.h"

namespace Settings {
namespace {

const auto kCatalogUrl = u"https://api.github.com/repos/slimedayu-crypto/"
	"telesrach-plugins/contents/plugins-sdk/plugins"_q;
const auto kFilesPrefix = u"https://raw.githubusercontent.com/"
	"slimedayu-crypto/telesrach-plugins/"_q;

rpl::event_stream<> Installs;

void Fetch(
		not_null<QNetworkAccessManager*> network,
		const QString &url,
		Fn<void(std::optional<QByteArray>)> done) {
	const auto reply = network->get(QNetworkRequest(QUrl(url)));
	QObject::connect(reply, &QNetworkReply::finished, network.get(), [=] {
		reply->deleteLater();
		done((reply->error() == QNetworkReply::NoError)
			? std::make_optional(reply->readAll())
			: std::nullopt);
	});
}

void Install(
		not_null<QNetworkAccessManager*> network,
		const QString &file,
		const QString &url) {
	Fetch(network, url, [=](std::optional<QByteArray> content) {
		auto target = QSaveFile(Plugins::Folder() + u"/"_q + file);
		if (!content
			|| !target.open(QIODevice::WriteOnly)
			|| (target.write(*content) != content->size())
			|| !target.commit()) {
			Ui::Toast::Show(u"Не удалось установить плагин"_q);
			return;
		}
		Plugins::Reload();
		Installs.fire({});
		Ui::Toast::Show(u"Плагин установлен: "_q + file);
	});
}

} // namespace

void PluginsStoreBox(not_null<Ui::GenericBox*> box) {
	box->setTitle(rpl::single(u"Магазин плагинов"_q));
	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	box->addRow(object_ptr<Ui::FlatLabel>(
		box,
		u"Плагины получают доступ к вашему аккаунту. Устанавливайте только "
		u"то, чему доверяете. Новый плагин выключен, пока вы его не "
		u"включите."_q,
		st::boxLabel));
	const auto status = box->addRow(object_ptr<Ui::FlatLabel>(
		box,
		u"Загрузка..."_q,
		st::boxLabel));
	const auto list = box->addRow(
		object_ptr<Ui::VerticalLayout>(box),
		style::margins());

	const auto network = box->lifetime().make_state<QNetworkAccessManager>();
	Fetch(network, kCatalogUrl, [=](std::optional<QByteArray> content) {
		for (const auto &value : QJsonDocument::fromJson(
				content.value_or(QByteArray())).array()) {
			const auto entry = value.toObject();
			const auto file = entry.value(u"name"_q).toString();
			const auto url = entry.value(u"download_url"_q).toString();
			if ((!file.endsWith(u".py"_q) && !file.endsWith(u".js"_q))
				|| file.contains('/')
				|| file.contains('\\')
				|| !url.startsWith(kFilesPrefix)) {
				continue;
			}
			const auto button = list->add(object_ptr<Ui::SettingsButton>(
				list,
				rpl::single(u"Установить "_q + file),
				st::settingsButtonNoIcon));
			button->setClickedCallback([=] {
				Install(network, file, url);
			});
		}
		if (list->count()) {
			status->hide();
		} else {
			status->setText(u"Не удалось загрузить каталог"_q);
		}
		list->resizeToWidth(box->width());
	});
}

rpl::producer<> PluginInstalls() {
	return Installs.events();
}

} // namespace Settings
