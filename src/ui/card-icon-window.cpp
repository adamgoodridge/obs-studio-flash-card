#include "card-icon-window.hpp"

#include "app-constants.hpp"

#include <QListWidget>
#include <QVBoxLayout>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QRect>
#include <QColor>
#include <QFont>
#include <QScreen>
#include <QGuiApplication>
#include <QCloseEvent>

CardIconWindow::CardIconWindow(QWidget *parent)
	: QWidget(parent)
{
	setWindowTitle("Flash Card Icons");
	setWindowFlags(Qt::Window | Qt::WindowStaysOnTopHint);
	setWindowModality(Qt::NonModal);
	setAttribute(Qt::WA_DeleteOnClose, false);
	resize(640, 420);
	list = new QListWidget(this);
	list->setViewMode(QListView::IconMode);
	list->setResizeMode(QListView::Adjust);
	list->setIconSize(QSize(AppConstants::IconWidth,
				AppConstants::IconHeight));
	list->setGridSize(QSize(AppConstants::IconGridWidth,
				AppConstants::IconGridHeight));
	list->setSelectionMode(QAbstractItemView::SingleSelection);
	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->addWidget(list);
	connect(list, &QListWidget::itemClicked,
		this, [this](QListWidgetItem *item) {
			emit cardSelected(list->row(item));
		});
}

void CardIconWindow::setCards(const QStringList &cards,
			      const QStringList &spoken)
{
	cardTexts = cards;
	spokenTexts = spoken;
	list->clear();
	for (int i = 0; i < cardTexts.size(); ++i) {
		QString card = cardTexts[i].isEmpty()
			? "(No card text)" : cardTexts[i];
		QString speech = spokenTexts[i].isEmpty()
			? "(No spoken text)" : spokenTexts[i];
		QListWidgetItem *item =
			new QListWidgetItem(card + "  —  " + speech, list);
		item->setToolTip("Card: " + card + "\nSpeak: " + speech);

		QPixmap pixmap(AppConstants::IconWidth,
			       AppConstants::IconHeight);
		pixmap.fill(QColor(AppConstants::DefaultBackgroundHex));
		QPainter painter(&pixmap);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(QColor(AppConstants::IconTextHex));
		painter.setFont(QFont("Arial", 12, QFont::Bold));
		painter.drawText(QRect(10, 8, 160, 48),
				 Qt::AlignCenter | Qt::TextWordWrap, card);
		painter.setFont(QFont("Arial", 8));
		painter.setPen(QColor(AppConstants::IconAccentHex));
		painter.drawText(QRect(10, 64, 160, 28),
				 Qt::AlignCenter | Qt::TextWordWrap, speech);
		painter.end();
		item->setIcon(QIcon(pixmap));
	}
}

void CardIconWindow::setSelectedIndex(int index)
{
	if (index >= 0 && index < list->count())
		list->setCurrentRow(index);
}

void CardIconWindow::open()
{
	QScreen *screen = QGuiApplication::primaryScreen();
	if (screen) {
		QRect area = screen->availableGeometry();
		move(area.center() - rect().center());
	}
	if (!isVisible())
		show();
	emit windowOpened();
}

void CardIconWindow::closeEvent(QCloseEvent *event)
{
	emit windowClosed();
	QWidget::closeEvent(event);
}
