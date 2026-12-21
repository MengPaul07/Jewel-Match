#pragma once

#include <QTimeLine>
#include <QWidget>

class QLabel;

class Announcer final : public QWidget {
public:
    enum Mood { Normal, Hint, Happy, Combo, Retry };
    explicit Announcer(QLabel *caption, QWidget *parent);
    void announce(const QString &text, Mood mood = Normal);

private:
    QLabel *caption;
    QTimeLine reaction{1050};
    Mood mood = Normal;
    bool blinking = false;
    void paintEvent(QPaintEvent *) override;
};
