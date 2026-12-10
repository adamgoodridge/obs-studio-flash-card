#pragma once

#include <QWidget>
#include <QStringList>

class QListWidget;

class CardIconWindow : public QWidget {
	Q_OBJECT
public:
	explicit CardIconWindow(QWidget *parent = nullptr);
	void setCards(const QStringList &cardTexts,
		      const QStringList &spokenTexts);
	void setSelectedIndex(int index);
	void open();
protected:
	void closeEvent(QCloseEvent *event) override;

signals:
	void cardSelected(int index);
	void windowOpened();
	void windowClosed();

private:
	void createIcon(QString &target);
	QListWidget *list;
	QStringList cardTexts;
	QStringList spokenTexts;
};
