#include "announcer.h"

#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>

Announcer::Announcer(QLabel *caption, QWidget *parent)
    : QWidget(parent), caption(caption)
{
    setObjectName("announcer");
    setFixedHeight(64);
    auto *labels = new QVBoxLayout(this);
    labels->setContentsMargins(85, 7, 14, 7);
    labels->setSpacing(0);
    auto *name = new QLabel(tr("小星  ·  棋盘助手"), this);
    name->setStyleSheet("color:#74ecff; font: bold 12px 'Microsoft YaHei UI';");
    auto *row = new QHBoxLayout;
    row->setSpacing(5);
    row->addWidget(name, 1);
    auto *speed = new QComboBox(this);
    speed->setObjectName("speed");
    speed->setAccessibleName(tr("回放速度"));
    speed->setToolTip(tr("选择回放速度"));
    for (double rate : {0.5, 1., 2.})
        speed->addItem(QString("%1×").arg(rate), rate);
    speed->setCurrentIndex(1);
    speed->setFixedSize(62, 22);
    speed->setStyleSheet("QComboBox { color:#b9faff; background:#16294b; font:bold 12px 'Segoe UI';"
        "border:1px solid #416491; border-radius:5px; padding-left:5px; }"
        "QComboBox QAbstractItemView { color:white; background:#142445; selection-background-color:#385792; }");
    auto *replay = new QPushButton(tr("▶  回放"), this);
    replay->setObjectName("replay");
    replay->setFixedSize(64, 22);
    replay->setCursor(Qt::PointingHandCursor);
    replay->setToolTip(tr("按选定速度重看上一回合，不改变棋盘与分数"));
    replay->setStyleSheet("QPushButton { color:#85fff2; background:#173650; border:1px solid #388eaa;"
        "border-radius:5px; font:bold 12px 'Microsoft YaHei UI'; } QPushButton:hover {background:#205477;}"
        "QPushButton:disabled {color:#889cb9; background:#16213b; border-color:#385071;}");
    row->addWidget(speed);
    row->addWidget(replay);
    labels->addLayout(row);
    caption->setObjectName("status");
    caption->setAccessibleName(tr("小星的消息"));
    caption->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    labels->addWidget(caption);

    // 表情动画独立播放，不阻塞交换、撤销或下一回合。
    reaction.setUpdateInterval(16);
    reaction.setEasingCurve(QEasingCurve::Linear);
    connect(&reaction, &QTimeLine::valueChanged, this, [this] { update(); });
    connect(&reaction, &QTimeLine::finished, this, [this] {
        mood = Normal;
        update();
    });
    auto *blink = new QTimer(this);
    blink->setInterval(3700);
    connect(blink, &QTimer::timeout, this, [this] {
        if (!isVisible() || mood != Normal)
            return;
        blinking = true;
        update();
        QTimer::singleShot(125, this, [this] { blinking = false; update(); });
    });
    blink->start();
}

void Announcer::announce(const QString &text, Mood expression)
{
    caption->setText(text);
    reaction.stop();
    mood = expression;
    if (mood != Normal) {
        reaction.setCurrentTime(0);
        reaction.start();
    }
    update();
}

void Announcer::paintEvent(QPaintEvent *)
{
    const qreal t = reaction.currentValue();
    const bool happy = mood == Happy || mood == Combo;
    const qreal bounce = mood == Normal ? 0 : std::sin(t * 3.14159);
    const QColor light = mood == Combo || mood == Hint ? "#ffda72" : "#72f5ff";
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QPainterPath bubble;
    const qreal right = width() - 4;
    bubble.moveTo(69, 25);
    bubble.lineTo(59, 32);
    bubble.lineTo(69, 39);
    bubble.lineTo(69, 50);
    bubble.quadTo(69, 61, 80, 61);
    bubble.lineTo(right - 11, 61);
    bubble.quadTo(right, 61, right, 50);
    bubble.lineTo(right, 14);
    bubble.quadTo(right, 3, right - 11, 3);
    bubble.lineTo(80, 3);
    bubble.quadTo(69, 3, 69, 14);
    bubble.closeSubpath();
    QLinearGradient panel(69, 0, right, 64);
    panel.setColorAt(0, QColor("#102c46"));
    panel.setColorAt(1, QColor("#141832"));
    QColor rim = light;
    rim.setAlphaF(.32 + bounce * .57);
    p.setPen(QPen(rim, 1.2));
    p.setBrush(panel);
    p.drawPath(bubble);

    // 连消时跃起两次，普通得分时微微上浮，未消除时轻轻摇头。
    p.translate(30, 33 - (happy ? 5 : 2) * bounce);
    if (mood == Combo)
        p.translate(0, 3 * std::sin(t * 4 * 3.14159) * bounce);
    if (mood == Retry)
        p.rotate(10 * std::sin(t * 4 * 3.14159) * bounce);
    if (mood == Hint)
        p.rotate(10 * bounce);
    p.setPen(QPen(light, 1.7));
    p.drawLine(0, -12, 0, -19);
    p.setBrush(light);
    p.drawEllipse(QPointF(0, -20), 2.4, 2.4);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(-22, -5, 44, 13), 4, 4);
    QLinearGradient shell(-13, -14, 10, 17);
    shell.setColorAt(0, "#d8ffff");
    shell.setColorAt(1, "#718eff");
    p.setBrush(shell);
    p.drawRoundedRect(QRectF(-18, -14, 36, 32), 12, 12);
    p.setBrush(QColor("#091830"));
    p.drawRoundedRect(QRectF(-15, -10, 30, 21), 9, 9);
    p.setBrush(light);
    for (int x : {-6, 6}) {
        if (happy) {
            p.setPen(QPen(light, 2.5, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(QRectF(x - 3.2, -3, 6.4, 8), 10 * 16, 160 * 16);
        }
        else {
            const qreal h = blinking ? 1.8 : 8;
            p.drawRoundedRect(QRectF(x - 2, -h / 2, 4, h), 2, 2);
        }
    }
    if (mood == Combo) {
        p.setPen(Qt::NoPen);
        for (int x : {-1, 1}) {
            p.save();
            p.translate(x * 22, -11 - 9 * bounce);
            p.scale(bounce, bounce);
            p.drawPolygon(QPolygonF { {0,-6}, {1.6,-1.6}, {6,0}, {1.6,1.6},
                {0,6}, {-1.6,1.6}, {-6,0}, {-1.6,-1.6} });
            p.restore();
        }
    }
}
