#include "flash-card-settings.hpp"

#include <QDialogButtonBox>
#include <QCheckBox>
#include <QFormLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

void FlashCardSettings::createLayout()
{
	QFormLayout *form = new QFormLayout();
	form->addRow("Card width", widthSpin);
	form->addRow("Card height", heightSpin);
	form->addRow("Font size", fontSpin);
	form->addRow("Text color", textColorCombo);
	form->addRow("Background", backgroundCombo);
	form->addRow("Speech rate", rateSpin);
	form->addRow("Voice", voiceEdit);
	form->addRow("Speak on Select", speakOnSelectCheck);
	form->addRow("Card view", cardViewCombo);
	form->addRow("Border radius", radiusSpin);
	form->addRow("Autoplay gap", gapSpin);
	form->addRow("Text hex", textHexEdit);
	form->addRow("Background hex", backgroundHexEdit);

	QDialogButtonBox *buttons =
		new QDialogButtonBox(QDialogButtonBox::Close, this);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->addLayout(form);
	layout->addWidget(importButton);
	layout->addWidget(exportButton);
	layout->addWidget(buttons);
}
