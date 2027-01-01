

#include <qcheckbox.h>
#include <QComboBox>
#include <QDialog>
#include <QGridLayout>
#include <QLabel>
#include <QMainWindow>
#include <QTimer>
#include <qtextedit.h>

#include "obs.h"

#include <vector>

class QPushButton;
class SourceDock;

class SourceDockSettingsDialog : public QDialog {
	Q_OBJECT
	QGridLayout *mainLayout;
	QComboBox *sourceCombo;
	QLineEdit *titleEdit;
	QLineEdit *windowEdit;
	QCheckBox *visibleCheckBox;
	QCheckBox *previewCheckBox;
	QCheckBox *volMeterCheckBox;
	QCheckBox *volControlsCheckBox;
	QCheckBox *mediaControlsCheckBox;
	QCheckBox *switchSceneCheckBox;
	QCheckBox *showActiveCheckBox;
	QCheckBox *sceneItemsCheckBox;
	QCheckBox *propertiesCheckBox;
	QCheckBox *filtersCheckBox;
	QCheckBox *textInputCheckBox;

	QPushButton *addButton = nullptr;
	QLabel *hintLabel = nullptr;
	bool inputRowLinked = false;
	std::vector<bool> newDockOptions;

	int selectBoxColumn;

	// Collects the changes of a burst, such as loading a scene collection
	QTimer refreshTimer;

	static bool AddSource(void *data, obs_source_t *source);
	static void SourcesChanged(void *data, calldata_t *call_data);
	static void SourceRenamed(void *data, calldata_t *call_data);
	void RefreshSources();

	void AddClicked();
	void DeleteClicked();
	void SelectAllChanged();
	std::vector<QCheckBox *> InputCheckBoxes();
	SourceDock *InputRowDock();
	void InputCheckBoxChanged(size_t option);

public:
	SourceDockSettingsDialog(QMainWindow *parent = nullptr);
	~SourceDockSettingsDialog();
public slots:
	void RefreshTable();
	void SyncInputRow();
	void RefreshAll();

protected:
	virtual void mouseDoubleClickEvent(QMouseEvent *event) override;
};

class VerticalLabel : public QLabel {
	Q_OBJECT

public:
	explicit VerticalLabel(QWidget *parent = 0);
	explicit VerticalLabel(const QString &text, QWidget *parent = 0);

protected:
	void paintEvent(QPaintEvent *);
	QSize sizeHint() const;
	QSize minimumSizeHint() const;
};
