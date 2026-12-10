#pragma once

#include <QPushButton>

class QWidget;

class PushButtonBuilder {
public:
	explicit PushButtonBuilder(QWidget *container)
		: container(container)
	{
	}

	QPushButton *buildPushButton(const char *text,
				     bool checkable = false) const
	{
		QPushButton *button = new QPushButton(text, container);
		button->setCheckable(checkable);
		return button;
	}

private:
	QWidget *container;
};
