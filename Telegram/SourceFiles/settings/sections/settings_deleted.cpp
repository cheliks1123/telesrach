/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "settings/sections/settings_deleted.h"

#include "data/data_deleted_archive.h"
#include "settings/settings_common_session.h"
#include "ui/ui_utility.h"
#include "ui/vertical_list.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"

#include <QtCore/QLocale>

#include "styles/style_layers.h"
#include "styles/style_widgets.h"

namespace Settings {
namespace {

constexpr auto kLimit = 300;

class DeletedMessages final : public Section<DeletedMessages> {
public:
	DeletedMessages(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

DeletedMessages::DeletedMessages(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> DeletedMessages::title() {
	return rpl::single(u"Удалённые сообщения"_q);
}

void DeletedMessages::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	Ui::AddSkip(content);
	content->add(
		object_ptr<Ui::FlatLabel>(
			content,
			u"Сообщения, которые удалили собеседники. Они хранятся только "
			u"на этом компьютере, в файле deleted_messages.jsonl рядом с "
			u"папкой tdata."_q,
			st::boxLabel),
		st::boxRowPadding);
	Ui::AddSkip(content);
	Ui::AddDivider(content);
	Ui::AddSkip(content);

	const auto entries = Data::LoadDeleted(kLimit);
	if (entries.empty()) {
		content->add(
			object_ptr<Ui::FlatLabel>(
				content,
				u"Пока ничего не удалено."_q,
				st::boxLabel),
			st::boxRowPadding);
	}
	const auto locale = QLocale();
	for (const auto &entry : entries) {
		const auto header = entry.chat
			+ u" · "_q
			+ entry.author
			+ u" · "_q
			+ locale.toString(entry.date, QLocale::ShortFormat)
			+ u"\nудалено "_q
			+ locale.toString(entry.deletedAt, QLocale::ShortFormat);
		const auto label = content->add(
			object_ptr<Ui::FlatLabel>(
				content,
				header + u"\n"_q + entry.text,
				st::boxLabel),
			st::boxRowPadding);
		label->setSelectable(true);
		Ui::AddSkip(content);
		Ui::AddDivider(content);
		Ui::AddSkip(content);
	}
	Ui::ResizeFitChild(this, content);
}

} // namespace

Type DeletedMessagesId() {
	return DeletedMessages::Id();
}

} // namespace Settings
