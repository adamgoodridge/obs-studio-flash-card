#include "flash-card-dock.hpp"
#include "text-to-speech.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

#include <QComboBox>
#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QFont>
#include <QFontMetrics>
#include <QFileDialog>
#include <QListWidget>
#include <QTextStream>
#include <QFile>

#include <QStringList>
#include <QRegularExpression>

namespace {
constexpr const char *CARD_SOURCE_NAME = "Flash Card Text";
constexpr const char *CARD_BACKGROUND_NAME = "Flash Card Background";

uint32_t colorValue(const QString &name)
{
	if (name == "Amber")
		return 0xFFF59E0B;
	if (name == "Red")
		return 0xFFF87171;
	if (name == "Green")
		return 0xFF34D399;
	if (name == "Blue")
		return 0xFF60A5FA;
	if (name == "White")
		return 0xFFFFFFFF;
	if (name == "Black")
		return 0xFF000000;
	if (name == "Navy")
		return 0xFF111827;
	return 0xFF111827;
}

QString buildCenteredCardText(const QString &text, int boxWidth,
			      int boxHeight, int fontSize)
{
	(void)boxHeight;
	if (text.isEmpty())
		return {};

	QFont font("Arial", fontSize);
	QFontMetrics metrics(font);
	const int spaceWidth = qMax(1, metrics.horizontalAdvance(' '));

	auto wrapLine = [&](const QString &line) {
		QStringList wrapped;
		if (line.isEmpty()) {
			wrapped.append(QString());
			return wrapped;
		}

		QString current;
		for (const QString &word : line.split(' ', Qt::KeepEmptyParts)) {
			QString candidate =
				current.isEmpty() ? word : current + ' ' + word;
			if (!current.isEmpty() &&
			    metrics.horizontalAdvance(candidate) > boxWidth) {
				wrapped.append(current);
				current = word;
			} else {
				current = candidate;
			}
		}
		if (!current.isEmpty())
			wrapped.append(current);
		return wrapped;
	};

	QStringList lines;
	for (const QString &line : text.split('\n')) {
		const QStringList wrapped = wrapLine(line);
		lines.append(wrapped);
	}

	QString centered;
	for (int i = 0; i < lines.size(); ++i) {
		const int lineWidth = metrics.horizontalAdvance(lines[i]);
		const int leadingSpaces =
			qMax(0, (boxWidth - lineWidth) / (2 * spaceWidth));
		centered += QString(leadingSpaces, ' ') + lines[i];
		if (i + 1 < lines.size())
			centered += '\n';
	}
	return centered;
}

QStringList parseCsvRow(const QString &line)
{
	QStringList fields;
	QString field;
	bool quoted = false;

	for (int i = 0; i < line.size(); ++i) {
		const QChar ch = line[i];
		if (ch == '"') {
			if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
				field += '"';
				++i;
			} else {
				quoted = !quoted;
			}
		} else if (ch == ',' && !quoted) {
			fields.append(field.trimmed());
			field.clear();
		} else {
			field += ch;
		}
	}
	fields.append(field.trimmed());
	return fields;
}

obs_source_t *findOrCreateSource(const char *id, const char *name)
{
	obs_source_t *source = obs_get_source_by_name(name);
	if (source)
		return source;

	source = obs_source_create(id, name, nullptr, nullptr);
	return source;
}

void setSceneItemPositionAndSize(obs_scene_t *scene, obs_source_t *source,
				 const char *name, int x, int y)
{
	obs_sceneitem_t *item = obs_scene_find_source(scene, name);
	if (!item)
		item = obs_scene_add(scene, source);
	if (!item)
		return;

	struct vec2 pos;
	vec2_set(&pos, float(x), float(y));
	obs_sceneitem_set_pos(item, &pos);
	if (strcmp(name, CARD_SOURCE_NAME) == 0)
		obs_sceneitem_set_order(item, OBS_ORDER_MOVE_TOP);
	else
		obs_sceneitem_set_order(item, OBS_ORDER_MOVE_BOTTOM);
}
}

FlashCardDock::FlashCardDock(QWidget *parent)
	: QDockWidget(parent)
{
	setWindowTitle("Flash Card");
	setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

	QWidget *container = new QWidget(this);
	QVBoxLayout *layout = new QVBoxLayout(container);

	paragraphEditor = new QTextEdit(container);
	paragraphEditor->setPlaceholderText(
		"Paste text here. Separate paragraphs with a blank line.");
	paragraphEditor->setAcceptRichText(false);

	cardEditor = new QTextEdit(container);
	cardEditor->setPlaceholderText(
		"Enter different text for the on-screen card.");
	cardEditor->setAcceptRichText(false);
	cardEditor->setMaximumHeight(120);

	syncCardText = new QCheckBox(
		"Sync card text with selected paragraph", container);
	syncCardText->setChecked(true);

	paragraphStatus = new QLabel("Paragraph 0 of 0", container);
	paragraphStatus->setAlignment(Qt::AlignCenter);

	previousButton = new QPushButton("Previous", container);
	nextButton = new QPushButton("Next", container);
	speakButton = new QPushButton("Speak", container);
	stopButton = new QPushButton("Stop", container);
	importCsvButton = new QPushButton("Import CSV", container);
	cardList = new QListWidget(container);
	cardList->setMaximumHeight(180);
	cardList->setSelectionMode(QAbstractItemView::SingleSelection);

	cardWidth = new QSpinBox(container);
	cardWidth->setRange(200, 3840);
	cardWidth->setValue(1280);
	cardHeight = new QSpinBox(container);
	cardHeight->setRange(100, 2160);
	cardHeight->setValue(720);
	fontSize = new QSpinBox(container);
	fontSize->setRange(12, 200);
	fontSize->setValue(72);
	rate = new QSpinBox(container);
	rate->setRange(80, 300);
	rate->setValue(180);
	rate->setSuffix(" wpm");

	voice = new QLineEdit(container);
	voice->setPlaceholderText("Optional voice (macOS, e.g. Alex)");

	textColor = new QComboBox(container);
	textColor->addItems({"White", "Amber", "Red", "Green", "Blue", "Black"});
	textColor->setCurrentText("White");
	backgroundColor = new QComboBox(container);
	backgroundColor->addItems({"Navy", "Black", "Blue", "Green", "Red", "Amber"});
	backgroundColor->setCurrentText("Navy");

	QHBoxLayout *navigation = new QHBoxLayout();
	navigation->addWidget(previousButton);
	navigation->addWidget(nextButton);

	QHBoxLayout *speech = new QHBoxLayout();
	speech->addWidget(speakButton);
	speech->addWidget(stopButton);

	QFormLayout *settings = new QFormLayout();
	settings->addRow("Card width", cardWidth);
	settings->addRow("Card height", cardHeight);
	settings->addRow("Font size", fontSize);
	settings->addRow("Text color", textColor);
	settings->addRow("Background", backgroundColor);
	settings->addRow("Speech rate", rate);
	settings->addRow("Voice", voice);

	layout->addWidget(paragraphEditor);
	layout->addWidget(importCsvButton);
	layout->addWidget(cardList);
	layout->addLayout(navigation);
	layout->addWidget(paragraphStatus);
	layout->addWidget(new QLabel("Flash card text", container));
	layout->addWidget(cardEditor);
	layout->addWidget(syncCardText);
	layout->addLayout(speech);
	layout->addLayout(settings);
	layout->addStretch();
	container->setLayout(layout);
	setWidget(container);

	connect(paragraphEditor, &QTextEdit::textChanged,
		this, &FlashCardDock::rebuildParagraphs);
	connect(cardEditor, &QTextEdit::textChanged,
		this, &FlashCardDock::updateCardFromEditor);
	connect(syncCardText, &QCheckBox::toggled,
		this, &FlashCardDock::updateCardSync);
	connect(previousButton, &QPushButton::clicked,
		this, &FlashCardDock::previousParagraph);
	connect(nextButton, &QPushButton::clicked,
		this, &FlashCardDock::nextParagraph);
	connect(speakButton, &QPushButton::clicked,
		this, &FlashCardDock::speakParagraph);
	connect(stopButton, &QPushButton::clicked,
		this, &FlashCardDock::stopSpeaking);
	connect(importCsvButton, &QPushButton::clicked,
		this, &FlashCardDock::importCsv);
	connect(cardList, &QListWidget::itemClicked,
		this, &FlashCardDock::selectImportedCard);
	connect(cardList, &QListWidget::itemDoubleClicked,
		this, &FlashCardDock::doubleClickImportedCard);
	connect(cardWidth, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardDock::updatePreview);
	connect(cardHeight, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardDock::updatePreview);
	connect(fontSize, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardDock::updatePreview);
	connect(textColor, &QComboBox::currentTextChanged,
		this, &FlashCardDock::updatePreview);
	connect(backgroundColor, &QComboBox::currentTextChanged,
		this, &FlashCardDock::updatePreview);

	rebuildParagraphs();
}

void FlashCardDock::rebuildParagraphs()
{
	if (csvMode)
		return;

	QString text = paragraphEditor->toPlainText();
	QString normalized = text.replace("\r\n", "\n").replace('\r', '\n');

	paragraphs.clear();
	for (const QString &part : normalized.split(
		     QRegularExpression("\\n\\s*\\n"), Qt::SkipEmptyParts)) {
		QString paragraph = part.trimmed();
		if (!paragraph.isEmpty())
			paragraphs.append(paragraph);
	}

	if (currentParagraph >= paragraphs.size())
		currentParagraph = paragraphs.isEmpty() ? 0 : paragraphs.size() - 1;
	showCurrentParagraph();
}

void FlashCardDock::previousParagraph()
{
	if (currentParagraph > 0) {
		currentParagraph--;
		showCurrentParagraph();
	}
}

void FlashCardDock::nextParagraph()
{
	const int count = csvMode ? cardTexts.size() : paragraphs.size();
	if (currentParagraph + 1 < count) {
		currentParagraph++;
		showCurrentParagraph();
	}
}

void FlashCardDock::showCurrentParagraph()
{
	if (csvMode) {
		if (cardTexts.isEmpty()) {
			paragraphStatus->setText("Card 0 of 0");
			cardEditor->clear();
		} else {
			paragraphStatus->setText(
				QString("Card %1 of %2")
					.arg(currentParagraph + 1)
					.arg(cardTexts.size()));
			cardEditor->setPlainText(cardTexts[currentParagraph]);
		}
		updateCard();
		return;
	}

	if (paragraphs.isEmpty()) {
		paragraphStatus->setText("Paragraph 0 of 0");
		if (syncCardText->isChecked())
			cardEditor->clear();
		updateCard();
		return;
	}

	paragraphStatus->setText(
		QString("Paragraph %1 of %2")
			.arg(currentParagraph + 1)
			.arg(paragraphs.size()));
	if (syncCardText->isChecked())
		cardEditor->setPlainText(paragraphs[currentParagraph]);
	updateCard();
}

void FlashCardDock::updatePreview()
{
	updateCard();
}

void FlashCardDock::updateCardFromEditor()
{
	updateCard();
}

void FlashCardDock::updateCardSync(bool enabled)
{
	if (enabled && !paragraphs.isEmpty())
		cardEditor->setPlainText(paragraphs[currentParagraph]);
	updateCard();
}

void FlashCardDock::importCsv()
{
	const QString fileName = QFileDialog::getOpenFileName(
		this, "Import Flash Cards", {}, "CSV files (*.csv);;All files (*)");
	if (fileName.isEmpty())
		return;

	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
		return;

	cardTexts.clear();
	spokenTexts.clear();
	cardList->clear();
	csvMode = true;
	currentParagraph = 0;

	QTextStream stream(&file);
	stream.setEncoding(QStringConverter::Utf8);
	QStringList lines;
	while (!stream.atEnd())
		lines.append(stream.readLine());

	if (lines.isEmpty())
		return;

	lines[0].remove(QChar(0xfeff));
	const QStringList header = parseCsvRow(lines[0]);
	int cardColumn = -1;
	int textColumn = -1;
	for (int i = 0; i < header.size(); ++i) {
		const QString name = header[i].trimmed().toLower();
		if (name == "flash-card-text")
			cardColumn = i;
		else if (name == "text")
			textColumn = i;
	}
	if (cardColumn < 0)
		cardColumn = 0;
	if (textColumn < 0)
		textColumn = header.size() > 1 ? 1 : 0;

	for (int row = 1; row < lines.size(); ++row) {
		if (lines[row].trimmed().isEmpty())
			continue;
		const QStringList fields = parseCsvRow(lines[row]);
		const QString card =
			cardColumn < fields.size() ? fields[cardColumn].trimmed()
						   : QString();
		const QString spoken =
			textColumn < fields.size() ? fields[textColumn].trimmed()
						   : QString();
		if (card.isEmpty() && spoken.isEmpty())
			continue;

		cardTexts.append(card);
		spokenTexts.append(spoken);
		cardList->addItem(card.isEmpty() ? spoken : card);
	}

	if (!cardTexts.isEmpty())
		cardList->setCurrentRow(0);
	showCurrentParagraph();
}

void FlashCardDock::selectImportedCard(QListWidgetItem *item)
{
	if (!csvMode)
		return;
	const int row = cardList->row(item);
	if (row < 0 || row >= cardTexts.size())
		return;
	currentParagraph = row;
	showCurrentParagraph();
	TextToSpeech::stop();
	TextToSpeech::speak(spokenTexts[row], rate->value(),
			    voice->text().trimmed());
}

void FlashCardDock::doubleClickImportedCard(QListWidgetItem *item)
{
	selectImportedCard(item);
}

void FlashCardDock::updateCard()
{
	QString text = cardEditor->toPlainText();
	const int width = cardWidth->value();
	const int height = cardHeight->value();
	const int size = fontSize->value();
	const uint32_t foreground = colorValue(textColor->currentText());
	const uint32_t background = colorValue(backgroundColor->currentText());
	text = buildCenteredCardText(text, width, height, size);
	QFontMetrics textMetrics(QFont("Arial", size));
	const int renderedHeight =
		textMetrics.height() * qMax(1, text.count('\n') + 1);
	const int textY = qMax(0, (height - renderedHeight) / 2);

	obs_source_t *sceneSource =
		obs_frontend_get_current_scene();
	if (!sceneSource)
		return;
	obs_scene_t *scene = obs_scene_from_source(sceneSource);
	if (!scene) {
		obs_source_release(sceneSource);
		return;
	}

	obs_source_t *textSource =
		findOrCreateSource("text_ft2_source_v2", CARD_SOURCE_NAME);
	if (!textSource) {
		textSource =
			findOrCreateSource("text_ft2_source", CARD_SOURCE_NAME);
	}

	obs_source_t *backgroundSource =
		findOrCreateSource("color_source", CARD_BACKGROUND_NAME);

	if (textSource) {
		obs_data_t *settings = obs_source_get_settings(textSource);
		if (!settings)
			settings = obs_data_create();

		obs_data_t *font = obs_data_create();
		obs_data_set_string(font, "face", "Arial");
		obs_data_set_int(font, "size", size);
		obs_data_set_string(font, "style", "");
		obs_data_set_obj(settings, "font", font);

		obs_data_set_string(settings, "text", text.toUtf8().constData());
		obs_data_set_int(settings, "color", foreground);
		obs_data_set_int(settings, "color1", foreground);
		obs_data_set_int(settings, "custom_width", width);
		obs_data_set_bool(settings, "word_wrap", false);
		obs_source_update(textSource, settings);

		setSceneItemPositionAndSize(
			scene, textSource, CARD_SOURCE_NAME, 0, textY);
		obs_source_release(textSource);
		obs_data_release(font);
		obs_data_release(settings);
	}

	if (backgroundSource) {
		obs_data_t *settings = obs_source_get_settings(backgroundSource);
		if (!settings)
			settings = obs_data_create();

		obs_data_set_int(settings, "color", background);
		obs_data_set_int(settings, "width", width);
		obs_data_set_int(settings, "height", height);
		obs_source_update(backgroundSource, settings);

		setSceneItemPositionAndSize(
			scene, backgroundSource, CARD_BACKGROUND_NAME, 0, 0);
		obs_source_release(backgroundSource);
		obs_data_release(settings);
	}

	obs_source_release(sceneSource);
}

void FlashCardDock::speakParagraph()
{
	if (csvMode) {
		if (spokenTexts.isEmpty())
			return;
		TextToSpeech::stop();
		TextToSpeech::speak(spokenTexts[currentParagraph], rate->value(),
				    voice->text().trimmed());
		return;
	}

	if (paragraphs.isEmpty())
		return;

	TextToSpeech::stop();
	TextToSpeech::speak(paragraphs[currentParagraph], rate->value(),
			    voice->text().trimmed());
}

void FlashCardDock::stopSpeaking()
{
	TextToSpeech::stop();
}
