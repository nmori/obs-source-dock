
#include "source-dock-settings.hpp"

#include <QLabel>

#include <obs-module.h>
#include <QCheckBox>
#include <QAbstractItemView>
#include <QCompleter>
#include <QDockWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTextEdit>

#include <algorithm>
#include <iterator>

#include "source-dock.hpp"

#ifndef QT_UTF8
#define QT_UTF8(str) QString::fromUtf8(str)
#endif
#ifndef QT_TO_UTF8
#define QT_TO_UTF8(str) str.toUtf8().constData()
#endif

// Dock options in the order of the check box columns
struct DockOption {
	bool (*enabled)(SourceDock *);
	void (*set)(SourceDock *, bool);
};

#define DOCK_OPTION(name)                                                                \
	{[](SourceDock *d) { return d->name##Enabled(); }, [](SourceDock *d, bool on) { \
		 if (on)                                                                 \
			 d->Enable##name();                                              \
		 else                                                                    \
			 d->Disable##name();                                             \
	 }}

static const DockOption dock_options[] = {
	{[](SourceDock *d) {
		 const auto window = dynamic_cast<QMainWindow *>(d->parent()->parent());
		 return !d->parentWidget()->isHidden() && !(window && window->isHidden());
	 },
	 [](SourceDock *d, bool on) {
		 d->parentWidget()->setVisible(on);
		 const auto window = dynamic_cast<QMainWindow *>(d->parent()->parent());
		 if (on && window)
			 window->show();
	 }},
	DOCK_OPTION(Preview),
	DOCK_OPTION(VolMeter),
	DOCK_OPTION(VolControls),
	DOCK_OPTION(MediaControls),
	DOCK_OPTION(SwitchScene),
	DOCK_OPTION(ShowActive),
	DOCK_OPTION(Properties),
	DOCK_OPTION(Filters),
	DOCK_OPTION(TextInput),
	DOCK_OPTION(SceneItems),
};
static constexpr int first_option_column = 3;
static const char *const source_list_signals[] = {"source_create", "source_remove", "source_destroy"};
static constexpr size_t switch_scene_option = 5;
static constexpr size_t scene_items_option = 10;

// Gray out the options that only work for scenes, otherwise clicking them seems to do nothing.
// A dock that follows the selected source can become a scene at any time, so it keeps them all.
static void UpdateOptionAvailable(QCheckBox *box, size_t option, SourceDock *dock)
{
	bool available = true;
	if (dock && !dock->GetSelected() && dock->GetSource()) {
		obs_source_t *source = dock->GetSource();
		if (option == switch_scene_option)
			available = obs_source_is_scene(source);
		else if (option == scene_items_option)
			available = obs_source_is_scene(source) || obs_source_is_group(source);
	}
	box->setEnabled(available);
	box->setToolTip(available ? QString() : QT_UTF8(obs_module_text("OnlyForScenes")));
}

SourceDockSettingsDialog::SourceDockSettingsDialog(QMainWindow *parent)
	: QDialog(parent),
	  mainLayout(new QGridLayout),
	  sourceCombo(new QComboBox()),
	  titleEdit(new QLineEdit()),
	  windowEdit(new QLineEdit()),
	  visibleCheckBox(new QCheckBox()),
	  previewCheckBox(new QCheckBox()),
	  volMeterCheckBox(new QCheckBox()),
	  volControlsCheckBox(new QCheckBox()),
	  mediaControlsCheckBox(new QCheckBox()),
	  switchSceneCheckBox(new QCheckBox()),
	  showActiveCheckBox(new QCheckBox()),
	  sceneItemsCheckBox(new QCheckBox()),
	  propertiesCheckBox(new QCheckBox()),
	  filtersCheckBox(new QCheckBox()),
	  textInputCheckBox(new QCheckBox())
{
	int idx = 0;

	mainLayout->setContentsMargins(0, 0, 0, 0);
	auto label = new QLabel(QT_UTF8(obs_module_text("Source")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new QLabel(QT_UTF8(obs_module_text("Title")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new QLabel(QT_UTF8(obs_module_text("Window")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("Visible")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("Preview")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("VolumeMeter")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("AudioControls")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("MediaControls")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("SwitchScene")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("ShowActive")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("Properties")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("Filters")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("TextInput")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);
	label = new VerticalLabel(QT_UTF8(obs_module_text("SceneItems")));
	label->setStyleSheet("font-weight: bold;");
	mainLayout->addWidget(label, 0, idx++, Qt::AlignCenter);

	selectBoxColumn = idx;

	auto checkbox = new QCheckBox;
	mainLayout->addWidget(checkbox, 0, idx++, Qt::AlignCenter);
	mainLayout->setColumnStretch(0, 1);
	mainLayout->setColumnStretch(1, 1);

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(checkbox, &QCheckBox::checkStateChanged, [this]() { SelectAllChanged(); });
#else
	connect(checkbox, &QCheckBox::stateChanged, [this]() { SelectAllChanged(); });
#endif

	idx = 0;

	sourceCombo->setEditable(true);
	auto *completer = sourceCombo->completer();
	completer->setCaseSensitivity(Qt::CaseInsensitive);
	completer->setFilterMode(Qt::MatchContains);
	completer->setCompletionMode(QCompleter::PopupCompletion);
	RefreshSources();
	mainLayout->addWidget(sourceCombo, 1, idx++);

	connect(sourceCombo, &QComboBox::editTextChanged, this, &SourceDockSettingsDialog::SyncInputRow);

	mainLayout->addWidget(titleEdit, 1, idx++);

	mainLayout->addWidget(windowEdit, 1, idx++);

	visibleCheckBox->setChecked(true);
	mainLayout->addWidget(visibleCheckBox, 1, idx++);

	previewCheckBox->setChecked(true);
	mainLayout->addWidget(previewCheckBox, 1, idx++);

	mainLayout->addWidget(volMeterCheckBox, 1, idx++);

	mainLayout->addWidget(volControlsCheckBox, 1, idx++);

	mainLayout->addWidget(mediaControlsCheckBox, 1, idx++);

	mainLayout->addWidget(switchSceneCheckBox, 1, idx++);

	mainLayout->addWidget(showActiveCheckBox, 1, idx++);

	mainLayout->addWidget(propertiesCheckBox, 1, idx++);

	mainLayout->addWidget(filtersCheckBox, 1, idx++);

	mainLayout->addWidget(textInputCheckBox, 1, idx++);

	mainLayout->addWidget(sceneItemsCheckBox, 1, idx++);

	addButton = new QPushButton(QT_UTF8(obs_module_text("Add")));
	connect(addButton, &QPushButton::clicked, [this]() { AddClicked(); });
	mainLayout->addWidget(addButton, 1, idx++, Qt::AlignCenter);

	hintLabel = new QLabel;
	hintLabel->setWordWrap(true);

	const auto inputs = InputCheckBoxes();
	for (size_t i = 0; i < inputs.size(); i++)
		connect(inputs[i], &QCheckBox::toggled, this, [this, i]() { InputCheckBoxChanged(i); });
	connect(titleEdit, &QLineEdit::textChanged, this, &SourceDockSettingsDialog::SyncInputRow);

	RefreshTable();

	auto controlArea = new QWidget;
	controlArea->setLayout(mainLayout);
	controlArea->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

	auto vlayout = new QVBoxLayout;
	vlayout->addWidget(controlArea);
	//vlayout->setAlignment(controlArea, Qt::AlignTop);
	auto widget = new QWidget;
	widget->setLayout(vlayout);
	widget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

	auto scrollArea = new QScrollArea;
	scrollArea->setWidget(widget);
	scrollArea->setWidgetResizable(true);

	auto closeButton = new QPushButton(QT_UTF8(obs_module_text("Close")));
	auto deleteButton = new QPushButton(QT_UTF8(obs_module_text("Delete")));
	auto ltCheckBox = new QCheckBox(QT_UTF8(obs_module_text("CornerTopLeft")));
	ltCheckBox->setChecked(parent->corner(Qt::TopLeftCorner) == Qt::LeftDockWidgetArea);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(ltCheckBox, &QCheckBox::checkStateChanged, [ltCheckBox]() {
#else
	connect(ltCheckBox, &QCheckBox::stateChanged, [ltCheckBox]() {
#endif
		auto main_window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
		main_window->setCorner(Qt::TopLeftCorner, ltCheckBox->isChecked() ? Qt::LeftDockWidgetArea : Qt::TopDockWidgetArea);
	});
	auto rtCheckBox = new QCheckBox(QT_UTF8(obs_module_text("CornerTopRight")));
	rtCheckBox->setChecked(parent->corner(Qt::TopRightCorner) == Qt::RightDockWidgetArea);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(rtCheckBox, &QCheckBox::checkStateChanged, [rtCheckBox]() {
#else
	connect(rtCheckBox, &QCheckBox::stateChanged, [rtCheckBox]() {
#endif
		auto main_window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
		main_window->setCorner(Qt::TopRightCorner,
				       rtCheckBox->isChecked() ? Qt::RightDockWidgetArea : Qt::TopDockWidgetArea);
	});
	auto rbCheckBox = new QCheckBox(QT_UTF8(obs_module_text("CornerBottomRight")));
	rbCheckBox->setChecked(parent->corner(Qt::BottomRightCorner) == Qt::RightDockWidgetArea);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(rbCheckBox, &QCheckBox::checkStateChanged, [rbCheckBox]() {
#else
	connect(rbCheckBox, &QCheckBox::stateChanged, [rbCheckBox]() {
#endif
		auto main_window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
		main_window->setCorner(Qt::BottomRightCorner,
				       rbCheckBox->isChecked() ? Qt::RightDockWidgetArea : Qt::BottomDockWidgetArea);
	});
	auto lbCheckBox = new QCheckBox(QT_UTF8(obs_module_text("CornerBottomLeft")));
	lbCheckBox->setChecked(parent->corner(Qt::BottomLeftCorner) == Qt::LeftDockWidgetArea);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(lbCheckBox, &QCheckBox::checkStateChanged, [lbCheckBox]() {
#else
	connect(lbCheckBox, &QCheckBox::stateChanged, [lbCheckBox]() {
#endif
		auto main_window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
		main_window->setCorner(Qt::BottomLeftCorner,
				       lbCheckBox->isChecked() ? Qt::LeftDockWidgetArea : Qt::BottomDockWidgetArea);
	});
	auto bottomLayout = new QHBoxLayout;
	bottomLayout->addWidget(deleteButton, 0, Qt::AlignLeft);
	auto cornerLabel = new QLabel(QT_UTF8(obs_module_text("Corners")));
	for (QWidget *w : {static_cast<QWidget *>(cornerLabel), static_cast<QWidget *>(ltCheckBox),
			   static_cast<QWidget *>(rtCheckBox), static_cast<QWidget *>(rbCheckBox),
			   static_cast<QWidget *>(lbCheckBox)})
		w->setToolTip(QT_UTF8(obs_module_text("CornersHint")));
	bottomLayout->addWidget(cornerLabel, 0, Qt::AlignCenter);
	bottomLayout->addWidget(ltCheckBox, 0, Qt::AlignCenter);
	bottomLayout->addWidget(rtCheckBox, 0, Qt::AlignCenter);
	bottomLayout->addWidget(rbCheckBox, 0, Qt::AlignCenter);
	bottomLayout->addWidget(lbCheckBox, 0, Qt::AlignCenter);
	bottomLayout->addWidget(closeButton, 0, Qt::AlignRight);

	connect(deleteButton, &QPushButton::clicked, [this]() { DeleteClicked(); });
	connect(closeButton, &QPushButton::clicked, [this]() { close(); });

	vlayout = new QVBoxLayout;
	vlayout->setContentsMargins(11, 11, 11, 11);
	vlayout->addWidget(hintLabel);
	vlayout->addWidget(scrollArea);
	vlayout->addLayout(bottomLayout);
	setLayout(vlayout);

	setWindowTitle(QT_UTF8(obs_module_text("SourceDocks")));
	setSizeGripEnabled(true);

	setMinimumSize(200, 200);
	// Large enough to show the docks below the input row
	resize(1000, 450);

	refreshTimer.setSingleShot(true);
	refreshTimer.setInterval(100);
	connect(&refreshTimer, &QTimer::timeout, this, &SourceDockSettingsDialog::RefreshAll);
	auto *sh = obs_get_signal_handler();
	for (const char *signal : source_list_signals)
		signal_handler_connect(sh, signal, SourcesChanged, this);
	signal_handler_connect(sh, "source_rename", SourceRenamed, this);
}

SourceDockSettingsDialog::~SourceDockSettingsDialog()
{
	auto *sh = obs_get_signal_handler();
	if (!sh)
		return;
	for (const char *signal : source_list_signals)
		signal_handler_disconnect(sh, signal, SourcesChanged, this);
	signal_handler_disconnect(sh, "source_rename", SourceRenamed, this);
}

// The signals can come from any thread, so only queue the work here
void SourceDockSettingsDialog::SourcesChanged(void *data, calldata_t *)
{
	auto *dialog = static_cast<SourceDockSettingsDialog *>(data);
	QMetaObject::invokeMethod(dialog, [dialog]() { dialog->refreshTimer.start(); }, Qt::QueuedConnection);
}

void SourceDockSettingsDialog::SourceRenamed(void *data, calldata_t *call_data)
{
	auto *dialog = static_cast<SourceDockSettingsDialog *>(data);
	const auto from = QT_UTF8(calldata_string(call_data, "prev_name"));
	const auto to = QT_UTF8(calldata_string(call_data, "new_name"));
	QMetaObject::invokeMethod(
		dialog,
		[dialog, from, to]() {
			if (!from.isEmpty() && dialog->sourceCombo->currentText() == from)
				dialog->sourceCombo->setEditText(to);
			dialog->refreshTimer.start();
		},
		Qt::QueuedConnection);
}

void SourceDockSettingsDialog::RefreshAll()
{
	// Do not change a list the user is choosing from
	if (sourceCombo->view()->isVisible() || sourceCombo->completer()->popup()->isVisible()) {
		refreshTimer.start();
		return;
	}
	RefreshSources();
	RefreshTable();
}

// Fill the source list again and keep what was chosen or typed
void SourceDockSettingsDialog::RefreshSources()
{
	const auto text = sourceCombo->currentText();
	const QSignalBlocker blocker(sourceCombo);
	sourceCombo->clear();
	sourceCombo->addItem("", QByteArray(""));
	sourceCombo->addItem(QT_UTF8(obs_module_text("CurrentSelectedSource")), QByteArray("CurrentSelectedSource"));
	obs_enum_scenes(AddSource, sourceCombo);
	obs_enum_sources(AddSource, sourceCombo);
	const int index = sourceCombo->findText(text, Qt::MatchExactly | Qt::MatchCaseSensitive);
	sourceCombo->setCurrentIndex(index);
	if (index < 0)
		sourceCombo->setEditText(text);
}

QMainWindow *GetSourceWindowByTitle(const QString window_name)
{
	if (window_name.isEmpty())
		return nullptr;
	for (const auto &it : source_windows) {
		if (it->windowTitle() == window_name) {
			return it;
		}
	}
	const auto main_window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	auto window = new QMainWindow();
	window->setWindowTitle(window_name);
	const auto label = new QLabel(window);
	label->setText("▣");
	const auto w = new QWidget(window);
	w->setFixedSize(30, 30);
	const auto l = new QHBoxLayout();
	l->addWidget(label);
	w->setLayout(l);
	window->setCentralWidget(w);
	window->setCorner(Qt::TopLeftCorner, main_window->corner(Qt::TopLeftCorner));
	window->setCorner(Qt::TopRightCorner, main_window->corner(Qt::TopRightCorner));
	window->setCorner(Qt::BottomRightCorner, main_window->corner(Qt::BottomRightCorner));
	window->setCorner(Qt::BottomLeftCorner, main_window->corner(Qt::BottomLeftCorner));
	window->show();
	source_windows.push_back(window);
	return window;
}

void update_selected_source();

void SourceDockSettingsDialog::AddClicked()
{
	const auto sn = sourceCombo->currentText();
	if (sn.isEmpty())
		return;
	const auto t2 = sn.toUtf8();
	const auto t3 = t2.constData();
	if (!t3 || !strlen(t3))
		return;
	auto title = titleEdit->text();
	if (title.isEmpty())
		title = sn;
	obs_source_t *source = nullptr;
	if (sn != QT_UTF8(obs_module_text("CurrentSelectedSource"))) {
		source = obs_get_source_by_name(t3);
		if (!source)
			return;
	}

	auto window_name = windowEdit->text();
	QMainWindow *main_window = GetSourceWindowByTitle(window_name);
	if (main_window == nullptr)
		main_window = static_cast<QMainWindow *>(obs_frontend_get_main_window());

	auto *tmp = new SourceDock(title, source == nullptr, main_window);
	if (source)
		tmp->SetSource(source);
	if (previewCheckBox->isChecked())
		tmp->EnablePreview();
	if (volMeterCheckBox->isChecked())
		tmp->EnableVolMeter();
	if (volControlsCheckBox->isChecked())
		tmp->EnableVolControls();
	if (mediaControlsCheckBox->isChecked())
		tmp->EnableMediaControls();
	if (switchSceneCheckBox->isChecked())
		tmp->EnableSwitchScene();
	if (showActiveCheckBox->isChecked())
		tmp->EnableShowActive();
	if (propertiesCheckBox->isChecked())
		tmp->EnableProperties();
	if (filtersCheckBox->isChecked())
		tmp->EnableFilters();
	if (textInputCheckBox->isChecked())
		tmp->EnableTextInput();
	if (sceneItemsCheckBox->isChecked())
		tmp->EnableSceneItems();

	auto t = title.toUtf8();
	if (!obs_frontend_add_dock_by_id(t.constData(), t.constData(), tmp)) {
		delete tmp;
		obs_source_release(source);
		return;
	}
	source_docks.push_back(tmp);
	const auto dock = static_cast<QDockWidget *>(tmp->parentWidget());

	if (visibleCheckBox->isChecked())
		dock->show();
	else
		dock->hide();

	if (!window_name.isEmpty()) {
		main_window->addDockWidget(Qt::LeftDockWidgetArea, dock);
		dock->setFloating(false);
		//main_window->focusWidget();
	}
	if (source)
		obs_source_release(source);
	else
		update_selected_source();

	RefreshTable();
}

void SourceDockSettingsDialog::RefreshTable()
{
	// Keep the docks that are marked for deletion marked
	std::vector<quintptr> marked;
	for (auto row = mainLayout->rowCount() - 1; row >= 2; row--) {
		for (auto col = mainLayout->columnCount() - 1; col >= 0; col--) {
			auto *item = mainLayout->itemAtPosition(row, col);
			if (item) {
				auto *box = col == selectBoxColumn ? qobject_cast<QCheckBox *>(item->widget()) : nullptr;
				if (box && box->isChecked())
					marked.push_back(box->property("dock").value<quintptr>());
				mainLayout->removeItem(item);
				delete item->widget();
				delete item;
			}
		}
	}
	auto row = 2;
	SourceDock *dock = nullptr;
	for (const auto &it : source_docks) {
		const char *source_name = nullptr;
		if (!it->GetSelected() && it->GetSource())
			source_name = obs_source_get_name(it->GetSource());
		QString sourceLabel = source_name ? QString::fromUtf8(source_name)
						 : QT_UTF8(obs_module_text("CurrentSelectedSource"));
		QString t = it->windowTitle();
		auto parent = dynamic_cast<QMainWindow *>(it->parent()->parent());
		if (!parent)
			parent = static_cast<QMainWindow *>(obs_frontend_get_main_window());
		auto col = 0;
		auto *label = new QLabel(sourceLabel);
		mainLayout->addWidget(label, row, col++);

		label = new QLabel(t);
		mainLayout->addWidget(label, row, col++);

		label = new QLabel(!parent || parent == obs_frontend_get_main_window() ? "" : parent->windowTitle());
		mainLayout->addWidget(label, row, col++);

		dock = it;

		for (size_t i = 0; i < std::size(dock_options); i++) {
			auto *optionBox = new QCheckBox;
			optionBox->setChecked(dock_options[i].enabled(dock));
			UpdateOptionAvailable(optionBox, i, dock);
			mainLayout->addWidget(optionBox, row, col++);
		}

		auto *checkBox = new QCheckBox;
		const auto id = reinterpret_cast<quintptr>(dock);
		checkBox->setProperty("dock", QVariant::fromValue(id));
		checkBox->setChecked(std::find(marked.begin(), marked.end(), id) != marked.end());
		mainLayout->addWidget(checkBox, row, col++, Qt::AlignCenter);

		// Enabling one option can change another, so update the whole row
		const auto syncRow = [this, dock, row]() {
			if (std::find(source_docks.begin(), source_docks.end(), dock) == source_docks.end())
				return;
			for (size_t i = 0; i < std::size(dock_options); i++) {
				auto *item = mainLayout->itemAtPosition(row, first_option_column + (int)i);
				auto *box = item ? qobject_cast<QCheckBox *>(item->widget()) : nullptr;
				if (!box)
					continue;
				const QSignalBlocker blocker(box);
				box->setChecked(dock_options[i].enabled(dock));
			}
			SyncInputRow();
		};
		auto *visibleBox = qobject_cast<QCheckBox *>(mainLayout->itemAtPosition(row, first_option_column)->widget());
		for (size_t i = 0; i < std::size(dock_options); i++) {
			auto *box = qobject_cast<QCheckBox *>(
				mainLayout->itemAtPosition(row, first_option_column + (int)i)->widget());
			// Apply first, then show what the dock really did, in one handler: the order of
			// toggled and checkStateChanged must not matter
			connect(box, &QCheckBox::toggled, box, [dock, i, syncRow](bool checked) {
				// The source and its dock can be gone before the table is refreshed
				if (std::find(source_docks.begin(), source_docks.end(), dock) == source_docks.end())
					return;
				dock_options[i].set(dock, checked);
				syncRow();
			});
		}
		// Follow the dock being closed or opened outside of this dialog
		if (auto *dockWidget = qobject_cast<QDockWidget *>(dock->parentWidget()))
			connect(dockWidget->toggleViewAction(), &QAction::toggled, visibleBox, syncRow,
				Qt::QueuedConnection);
		row++;
	}
	SyncInputRow();
}

std::vector<QCheckBox *> SourceDockSettingsDialog::InputCheckBoxes()
{
	return {visibleCheckBox,    previewCheckBox,    volMeterCheckBox, volControlsCheckBox, mediaControlsCheckBox, switchSceneCheckBox,
		showActiveCheckBox, propertiesCheckBox, filtersCheckBox,  textInputCheckBox,   sceneItemsCheckBox};
}

// The existing dock the input row describes, if there is one
SourceDock *SourceDockSettingsDialog::InputRowDock()
{
	const auto sourceName = sourceCombo->currentText();
	if (sourceName.isEmpty())
		return nullptr;
	const bool selected = sourceName == QT_UTF8(obs_module_text("CurrentSelectedSource"));
	const auto title = titleEdit->text().isEmpty() ? sourceName : titleEdit->text();
	for (const auto &it : source_docks) {
		if (it->windowTitle() != title || it->GetSelected() != selected)
			continue;
		if (selected || (it->GetSource() && sourceName == QT_UTF8(obs_source_get_name(it->GetSource()))))
			return it;
	}
	return nullptr;
}

// Show the state of the existing dock, or the options for a new one
void SourceDockSettingsDialog::SyncInputRow()
{
	auto *dock = InputRowDock();
	const auto inputs = InputCheckBoxes();
	if (dock && !inputRowLinked) {
		newDockOptions.clear();
		for (auto *box : inputs)
			newDockOptions.push_back(box->isChecked());
	}
	for (size_t i = 0; i < inputs.size(); i++) {
		const QSignalBlocker blocker(inputs[i]);
		if (dock)
			inputs[i]->setChecked(dock_options[i].enabled(dock));
		else if (inputRowLinked)
			inputs[i]->setChecked(newDockOptions[i]);
		UpdateOptionAvailable(inputs[i], i, dock);
	}
	inputRowLinked = dock != nullptr;
	addButton->setEnabled(!dock);
	hintLabel->setText(QT_UTF8(obs_module_text(dock ? "HintLinked" : "HintNew")));
}

void SourceDockSettingsDialog::InputCheckBoxChanged(size_t option)
{
	auto *dock = InputRowDock();
	if (!dock)
		return;
	dock_options[option].set(dock, InputCheckBoxes()[option]->isChecked());
	RefreshTable();
}

void SourceDockSettingsDialog::mouseDoubleClickEvent(QMouseEvent *event)
{
	QWidget *widget = childAt(event->pos());
	if (!widget)
		return;
	int index = mainLayout->indexOf(widget);
	if (index < 0)
		return;

	int row, column, row_span, col_span;
	mainLayout->getItemPosition(index, &row, &column, &row_span, &col_span);
	if (row < 2)
		return;
	QLayoutItem *item = mainLayout->itemAtPosition(row, 0);
	if (!item)
		return;
	auto label = dynamic_cast<QLabel *>(item->widget());
	if (!label)
		return;
	const QString sourceName = label->text();
	if (sourceName.isEmpty())
		return;

	item = mainLayout->itemAtPosition(row, 1);
	if (!item)
		return;
	label = dynamic_cast<QLabel *>(item->widget());
	if (!label)
		return;
	const QString title = label->text();
	if (title.isEmpty())
		return;

	sourceCombo->setCurrentText(sourceName);
	titleEdit->setText(title);
}

void SourceDockSettingsDialog::DeleteClicked()
{
	for (auto row = 2; row < mainLayout->rowCount(); row++) {
		auto *item = mainLayout->itemAtPosition(row, selectBoxColumn);
		if (!item)
			continue;
		auto *checkBox = dynamic_cast<QCheckBox *>(item->widget());
		if (!checkBox || !checkBox->isChecked())
			continue;

		item = mainLayout->itemAtPosition(row, 0);
		auto *label = dynamic_cast<QLabel *>(item->widget());
		if (!label)
			continue;
		std::string sourceName = label->text().toUtf8().constData();
		item = mainLayout->itemAtPosition(row, 1);
		label = dynamic_cast<QLabel *>(item->widget());
		if (!label)
			continue;
		auto title = label->text();
		for (auto it = source_docks.begin(); it != source_docks.end();) {
			if ((*it)->windowTitle() != title) {
				++it;
				continue;
			}
			if (!(*it)->GetSelected() && sourceName != obs_source_get_name((*it)->GetSource())) {
				++it;
				continue;
			}
			obs_frontend_remove_dock((*it)->objectName().toUtf8().constData());
			it = source_docks.erase(it);
		}
	}
	RefreshTable();
}

void SourceDockSettingsDialog::SelectAllChanged()
{
	auto *item = mainLayout->itemAtPosition(0, selectBoxColumn);
	auto *checkBox = dynamic_cast<QCheckBox *>(item->widget());
	bool checked = checkBox && checkBox->isChecked();
	for (auto row = 2; row < mainLayout->rowCount(); row++) {
		item = mainLayout->itemAtPosition(row, selectBoxColumn);
		if (!item)
			continue;
		auto *checkBox = dynamic_cast<QCheckBox *>(item->widget());
		if (!checkBox)
			continue;
		checkBox->setChecked(checked);
	}
}

bool SourceDockSettingsDialog::AddSource(void *data, obs_source_t *source)
{
	if (obs_source_removed(source))
		return true;
	const char *sn = obs_source_get_name(source);
	auto sourceCombo = static_cast<QComboBox *>(data);
	sourceCombo->addItem(QT_UTF8(sn), QByteArray(sn));
	return true;
}

VerticalLabel::VerticalLabel(QWidget *parent) : QLabel(parent) {}

VerticalLabel::VerticalLabel(const QString &text, QWidget *parent) : QLabel(text, parent) {}

void VerticalLabel::paintEvent(QPaintEvent *)
{
	QPainter painter(this);
	//painter.setPen(Qt::black);
	//painter.setBrush(Qt::Dense1Pattern);

	painter.rotate(90);

	painter.drawText(0, 0, text());
}

QSize VerticalLabel::minimumSizeHint() const
{
	QSize s = QLabel::minimumSizeHint();
	return QSize(s.height(), s.width());
}

QSize VerticalLabel::sizeHint() const
{
	QSize s = QLabel::sizeHint();
	return QSize(s.height(), s.width());
}
