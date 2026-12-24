#include "game.h"
#include "seqlist.h"
#include "announcer.h"
#include "spaceart.h"

#include <QApplication>
#include <QComboBox>
#include <QElapsedTimer>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>

namespace {
// 开关窗口共用一条时间线，快速关闭时从当前透明度反向播放。
class StarDialog : public QDialog {
    QVariantAnimation fade;
    QPoint resting;
    int resultCode = 0;
public:
    explicit StarDialog(QWidget *parent, Qt::WindowFlags flags = {})
        : QDialog(parent, flags) {
        fade.setStartValue(0.);
        fade.setEndValue(1.);
        fade.setEasingCurve(QEasingCurve::OutCubic);
        connect(&fade,&QVariantAnimation::valueChanged,this,[this](const QVariant &value){
            const double t = value.toDouble();
            setWindowOpacity(fade.direction() == QAbstractAnimation::Forward ? .25 + .75*t : t);
            move(resting + QPoint(0,qRound(16*(1-t))));
        });
        connect(&fade,&QVariantAnimation::finished,this,[this]{
            if (fade.direction() == QAbstractAnimation::Backward)
                QDialog::done(resultCode);
        });
    }
    void showEvent(QShowEvent *event) override {
        QDialog::showEvent(event);
        resting = pos();
        setWindowOpacity(.25);
        fade.setDuration(215);
        fade.start();
    }
    void done(int result) override {
        if (!isVisible() || !fade.currentTime()) return QDialog::done(result);
        resultCode = result;
        fade.setDirection(QAbstractAnimation::Backward);
        if (fade.state() == QAbstractAnimation::Stopped) {
            resting = pos();
            fade.setDuration(145);
            fade.start();
        }
    }
};

// 用切换前的棋盘做短暂淡出，新棋盘立即完成布局。
void dissolve(QWidget *window, const QPixmap &previous)
{
    auto *cover = new QLabel(window);
    cover->setAttribute(Qt::WA_TransparentForMouseEvents);
    cover->setGeometry(window->rect());
    cover->setPixmap(previous);
    auto *opacity = new QGraphicsOpacityEffect(cover);
    cover->setGraphicsEffect(opacity);
    auto *fade = new QPropertyAnimation(opacity,"opacity",cover);
    fade->setDuration(240);
    fade->setStartValue(1.);
    fade->setEndValue(0.);
    fade->setEasingCurve(QEasingCurve::InOutSine);
    QObject::connect(fade,&QPropertyAnimation::finished,cover,&QObject::deleteLater);
    cover->show();
    fade->start();
}
}

namespace {
const QStringList Titles{"初航者", "十步闪耀", "道具达人", "连锁大师", "徒手破冰", "星海领航员"};
const QStringList Rules{"首次通关", "十步内通过任意一关", "单关使用至少三次道具并通关",
    "单次操作连消三轮并通关", "不使用道具通关", "通过第十关"};

void showMedals(QWidget *parent)
{
    QSettings profile("JewelMatch","Journey");
    const int mask = profile.value("medals",0).toInt();
    StarDialog wall(parent);
    wall.setWindowTitle("星海荣誉 · 成就墙");
    wall.setStyleSheet(R"(
        QDialog {background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #0a1737,stop:1 #231849);}
        QLabel {color:#bdeaff;font:14px "Microsoft YaHei UI";}
        QPushButton {background:#214574;color:#c6faff;padding:8px;border-radius:10px;}
    )");
    auto *grid = new QGridLayout(&wall);
    grid->setContentsMargins(22,18,22,18);
    grid->setSpacing(12);
    auto *banner = new QLabel(QString("✦  星海荣誉     %1 / 6").arg(BitSet<6>(mask).count()));
    banner->setStyleSheet("color:#ffe8a6;font:bold 24px 'Microsoft YaHei UI';");
    grid->addWidget(banner,0,0,1,2);
    for (int i=0; i<Titles.size(); ++i) {
        const bool earned = mask & (1<<i);
        auto *card = new QLabel(QString("<center><span style='font-size:25px'>%1</span><br>"
            "<span style='font-size:19px;font-weight:700;letter-spacing:2px'>%2</span>"
            "<br><span style='font-size:13px'>%3</span></center>")
            .arg(earned ? "✦ ★ ✦" : "☆", Titles[i], Rules[i]));
        card->setAccessibleName(Titles[i]+(earned ? " 已解锁" : " 未解锁"));
        card->setStyleSheet(earned ?
            "background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #513681,stop:1 #1b456a);color:#ffe39a;border:1px solid #eabc67;border-radius:14px;padding:12px;" :
            "background:#182745;color:#a7bad7;border:1px solid #34476a;border-radius:14px;padding:12px;");
        grid->addWidget(card,1+i/2,i%2);
    }
    auto *close = new QPushButton("返回棋盘");
    QObject::connect(close,&QPushButton::clicked,&wall,&QDialog::accept);
    grid->addWidget(close,4,0,1,2);
    wall.exec();
}
}
#include <QRandomGenerator>
#include <QPushButton>
#include <QScreen>
#include <QShortcut>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <cmath>
#include <functional>

namespace {
constexpr int SwapMs = 240;
constexpr int ReboundMs = 205;
constexpr int StageMs = 170;

const char *const GemNames[] = { "空格", "蓝菱形", "红六边形", "绿方形", "金星形", "紫三角形", "彩虹球" };

QIcon actionIcon(const QString &name)
{
    QPixmap pix(48, 48);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.scale(2, 2);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(name == "hint" ? QColor("#102340") : QColor("#e3edff"), 1.9, Qt::SolidLine, Qt::RoundCap,
        Qt::RoundJoin));
    if (name == "hint") {
        QPainterPath bulb;
        bulb.moveTo(9, 17);
        bulb.cubicTo(9, 14, 5, 13, 5, 9);
        bulb.cubicTo(5, 0, 19, 0, 19, 9);
        bulb.cubicTo(19, 13, 15, 14, 15, 17);
        bulb.closeSubpath();
        p.drawPath(bulb);
        p.drawLine(10, 21, 14, 21);
    }
    else if (name == "undo") {
        p.drawPolyline(QPolygonF { { 9, 4 }, { 3, 10 }, { 9, 16 } });
        QPainterPath arrow;
        arrow.moveTo(4, 10);
        arrow.lineTo(13, 10);
        arrow.quadTo(21, 10, 21, 19);
        p.drawPath(arrow);
    }
    else {
        p.drawArc(QRectF(4, 4, 16, 16), 200 * 16, 310 * 16);
        p.drawPolyline(QPolygonF { { 3, 3 }, { 3, 9 }, { 9, 9 } });
    }
    return QIcon(pix);
}

// 按钮只负责输入和高亮。宝石由父控件统一画，跨格移动时不会被子控件裁掉。
class Tile final : public QPushButton {
public:
    explicit Tile(QWidget *parent)
        : QPushButton(parent)
    {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
        setFocusPolicy(Qt::StrongFocus);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        QPoint delta;
        switch (event->key()) {
        case Qt::Key_Left:
            delta.setX(-width());
            break;
        case Qt::Key_Right:
            delta.setX(width());
            break;
        case Qt::Key_Up:
            delta.setY(-height());
            break;
        case Qt::Key_Down:
            delta.setY(height());
            break;
        case Qt::Key_Enter:
        case Qt::Key_Return:
            if (!event->isAutoRepeat())
                click();
            return;
        default:
            QPushButton::keyPressEvent(event);
            return;
        }
        if (auto *next = parentWidget()->childAt(geometry().center() + delta))
            next->setFocus(Qt::TabFocusReason);
    }

    void paintEvent(QPaintEvent *) override
    {
        if (!isEnabled() || parentWidget()->property("dragging").toBool())
            return;
        const bool hint = property("hinted").toBool();
        const bool focus = hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange);
        if (!hint && !isChecked() && !underMouse() && !focus)
            return;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QColor color = hint ? "#ffdc66" : isChecked() ? "#62fff1" : "#afcaff";
        p.setPen(QPen(color, hint || isChecked() ? 2.6 : 1.2, hint ? Qt::DashLine : Qt::SolidLine));
        p.setBrush(QColor(color.red(), color.green(), color.blue(), isDown() ? 58 : 23));
        p.drawRoundedRect(QRectF(rect()).adjusted(2, 2, -2, -2), width() * .14, height() * .14);
        if (isChecked() && width() >= 34) {
            p.translate(width() / 2., height() / 2.);
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            for (int n = 0; n < 4; ++n) {
                const qreal y = 2 - height() / 2.;
                p.drawPolygon(QPolygonF { {-5,y}, {5,y}, {0,y+5} });
                p.rotate(90);
            }
        }
    }
};

using Gems = SeqList<int>;
enum class Phase { Start, Swap, Power, Convert, Rebound, Clear, Fall, Shuffle };
const char *const ToolNames[] = { "星锤", "爆破弹", "十字炮", "彩虹球" };
const char *const ToolHelp[] = { "点选单颗宝石清除", "点选中心，清除 3×3 格",
    "点选交点，清除整行整列", "点普通宝石，变成彩虹球" };
const QColor ToolColors[] = { "#6ce7ff", "#ffae68", "#ca96ff", "#ffdf75" };

class ToolButton final : public QPushButton {
public:
    const Game::Tool tool;
    explicit ToolButton(Game::Tool type, QWidget *parent) : QPushButton(parent), tool(type)
    {
        const char *const names[] = { "hammer", "bomb", "cross", "rainbow" };
        setObjectName(names[type]);
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(54);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        setToolTip(QString::fromUtf8(ToolHelp[type]) + (type == Game::Rainbow
            ? tr("。再和相邻宝石交换，消除全盘同色宝石。") : tr("。再次点击或按 Esc 取消。")));
    }

    void setStock(int amount, bool ready, bool armed)
    {
        setText(tr("× %1").arg(amount));
        setAccessibleName(QString::fromUtf8(ToolNames[tool]) + " " + text());
        setAccessibleDescription(toolTip());
        setChecked(armed);
        setEnabled(ready && amount > 0);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool compact = width() < 112;
        const QColor tint = ToolColors[tool];
        const bool lit = isChecked() || (isEnabled() && (underMouse() || hasFocus()));
        const auto box = QRectF(rect()).adjusted(1, 1, -1, -1);
        p.setPen(QPen(lit ? tint : QColor("#344e78"), isChecked() ? 2 : 1));
        p.setBrush(QColor("#101e38"));
        p.drawRoundedRect(box, 9, 9);
        if (lit) {
            QColor glow = tint;
            glow.setAlpha(isChecked() ? 56 : 24);
            p.setBrush(glow);
            p.drawRoundedRect(box, 9, 9);
        }
        if (!isEnabled())
            p.setOpacity(.45);
        p.save();
        p.translate(compact ? 16 : 26, 27 + int(isDown()));
        if (compact)
            p.scale(.68, .68);
        p.setPen(QPen(tint.lighter(135), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QLinearGradient metal(-9, -12, 8, 14);
        metal.setColorAt(0, tint.lighter(150));
        metal.setColorAt(.42, tint);
        metal.setColorAt(1, tint.darker(210));
        p.setBrush(metal);
        if (tool == Game::Hammer) {
            p.rotate(39);
            p.drawRoundedRect(QRectF(-2.8, -5, 5.6, 22), 2, 2);
            p.drawRoundedRect(QRectF(-13, -13, 26, 12), 3, 3);
            p.setPen(QPen(QColor("#137fa7"), 2));
            p.drawLine(-8, -12, -8, -2);
            p.drawLine(8, -12, 8, -2);
        }
        else if (tool == Game::Bomb) {
            p.drawPolyline(QPolygonF { {3,-6},{6,-13},{12,-14} });
            p.drawEllipse(QPointF(-2, 3), 12, 12);
            p.setBrush(QColor("#ffed93"));
            p.drawEllipse(QPointF(12, -14), 2.3, 2.3);
            p.setPen(QPen(QColor("#8e3c32"), 2.6));
            p.drawLine(-6, -1, 2, 7);
            p.drawLine(-6, 7, 2, -1);
        }
        else if (tool == Game::Cross) {
            for (int i = 0; i < 4; ++i) {
                p.drawPolygon(QPolygonF { {-3,-5},{-3,-10},{-6,-10},{0,-16},{6,-10},{3,-10},{3,-5} });
                p.rotate(90);
            }
            p.drawEllipse(QPointF(), 3, 3);
        }
        else {
            QConicalGradient rainbow(0, 0, 20);
            for (int i = 0; i <= 6; ++i)
                rainbow.setColorAt(i / 6., QColor::fromHsv((i * 60) % 360, 187, 250));
            p.setBrush(rainbow);
            p.drawEllipse(QPointF(), 14, 14);
            p.setBrush(Qt::white);
            p.drawPolygon(QPolygonF { {0,-10},{3,-3},{9,0},{3,3},{0,10},{-3,3},{-9,0},{-3,-3} });
        }
        p.restore();
        QFont label("Microsoft YaHei UI");
        label.setPixelSize(compact ? 12 : 14);
        label.setBold(true);
        p.setFont(label);
        p.setPen(QColor("#eff7ff"));
        const int left = compact ? 29 : 51;
        p.drawText(QRect(left, 6, width()-left, 22), Qt::AlignVCenter, QString::fromUtf8(ToolNames[tool]));
        label.setPixelSize(compact ? 11 : 12);
        p.setFont(label);
        p.setPen(tint);
        p.drawText(QRect(left, 26, width()-left, 21), Qt::AlignVCenter, text());
    }
};
struct Frame {
    Gems gems;
    qint64 score;
    Phase phase;
    Game::Pins pins{};
};

class Board final : public QWidget {
public:
    Board(int rows, int cols, QLabel *status, QWidget *parent)
        : QWidget(parent)
        , rows(rows)
        , cols(cols)
        , status(status)
    {
        for (int id = 1; id <= Game::Orb; ++id)
            art[id] = SpaceArt::gem(id);
        setMinimumSize(22 * cols + 24, 22 * rows + 24);
        follow.setTimerType(Qt::PreciseTimer);
        follow.setInterval(12);
        connect(&follow, &QTimer::timeout, this, &Board::advancePreview);
        for (int i = 0; i < rows * cols; ++i) {
            auto *tile = new Tile(this);
            tile->installEventFilter(this);
            tiles.append(tile);
        }
    }

    const int rows, cols;
    QLabel *const status;
    SeqList<Tile *> tiles;
    Game::Pins ice;
    QPixmap art[Game::Orb + 1];
    QPixmap grid;
    Gems current;
    SeqList<Frame> frames, saved;
    SeqList<int> hits;
    int savedFirst = -1, savedSecond = -1;
    bool replaying = false;
    Game::Tool savedTool = Game::NoTool;
    int first = 0, second = 0;
    int step = 0;
    qreal progress = 0;
    bool recording = false;
    std::function<void(int, int, qreal)> drop;
    Game::Tool targeting = Game::NoTool;
    std::function<SeqList<int>(int)> targets;
    SeqList<int> highlighted;
    int earned = 0;
    Game::Tool fired = Game::NoTool;

    struct Drag {
        int source = -1, target = -1;
        QPointF press, offset;
        bool active = false;
        QString previousStatus;
    } drag;

    // 光标决定目标，预览记录已经走过的弧线。跨格、转向和取消都从当前位置过渡。
    struct Preview {
        int source = -1, other = -1;
        qreal progress = 0;
        int next = -1;
        qreal goal = 0;
    } preview;
    QTimer follow;
    QElapsedTimer clock;

    void resetPreview()
    {
        follow.stop();
        preview = {};
    }

    void aimPreview(int other, qreal goal)
    {
        if (preview.next == other && preview.goal == goal)
            return;
        preview.next = other;
        preview.goal = goal;
        if (!follow.isActive()) {
            clock.start();
            follow.start();
        }
    }

    void advancePreview()
    {
        // 按实际时间跟随，限制单帧位移。换方向时先让旧邻格退回原位。
        const qreal ms = qBound(1LL, clock.restart(), 32LL);
        if (preview.progress == 0) {
            preview.source = drag.source;
            preview.other = preview.next;
        }
        const qreal goal = preview.other == preview.next ? preview.goal : 0.;
        const qreal gap = goal - preview.progress;
        const qreal limit = ms / 135.;
        preview.progress += qBound(-limit, gap * (1 - std::exp(-ms / 23.)), limit);
        if (std::abs(goal - preview.progress) < .005) {
            preview.progress = goal;
            if (goal == preview.goal) {
                follow.stop();
                if (goal == 0)
                    resetPreview();
            }
        }
        update();
    }

    void cancelDrag()
    {
        if (drag.source < 0)
            return;
        auto *tile = tiles[drag.source];
        if (drag.active) {
            status->setText(drag.previousStatus);
            setProperty("dragging", false);
            aimPreview(-1, 0.);
        }
        drag = {};
        tile->setDown(false);
        tile->setCursor(Qt::PointingHandCursor);
        update();
    }

    // Qt 将移动和松开事件发给按下时的格子。用棋盘坐标命中目标，防止跨行、斜换或跳格。
    bool eventFilter(QObject *object, QEvent *event) override
    {
        const auto type = event->type();
        if (targeting != Game::NoTool && isEnabled()) {
            if (type == QEvent::Enter || type == QEvent::FocusIn || type == QEvent::HoverEnter) {
                highlighted = targets(tiles.indexOf(static_cast<Tile *>(object)));
                update();
            }
            else if (type == QEvent::Leave || type == QEvent::FocusOut) {
                highlighted.clear();
                update();
            }
            // 道具瞄准仅接受单格点击，拖到别格松手不消耗库存。
            return false;
        }
        if (type == QEvent::WindowDeactivate || type == QEvent::UngrabMouse || type == QEvent::Hide
            || (type == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape)) {
            cancelDrag();
            return false;
        }
        const bool press = type == QEvent::MouseButtonPress || type == QEvent::MouseButtonDblClick;
        const bool release = type == QEvent::MouseButtonRelease;
        if (!isEnabled() || (!press && !release && type != QEvent::MouseMove))
            return false;
        auto *mouse = static_cast<QMouseEvent *>(event);
        if ((press || release) && mouse->button() != Qt::LeftButton)
            return false;
        auto *tile = static_cast<Tile *>(object);
        const QPointF point = tile->mapToParent(mouse->position());
        if (press) {
            cancelDrag();
            resetPreview();
            drag.source = tiles.indexOf(tile);
            drag.press = point;
            tile->setFocus(Qt::MouseFocusReason);
            tile->setDown(true);
            return true;
        }
        if (drag.source < 0 || tiles[drag.source] != tile)
            return false;
        if (!release && !(mouse->buttons() & Qt::LeftButton)) {
            cancelDrag();
            return true;
        }
        drag.offset = point - drag.press;
        const int side = tile->width();
        const int threshold = qBound(3, QApplication::startDragDistance(), side / 3);
        if (!drag.active && drag.offset.manhattanLength() >= threshold) {
            drag.active = true;
            drag.previousStatus = status->text();
            setProperty("dragging", true);
            tile->setCursor(Qt::ClosedHandCursor);
        }
        const int hit = tiles.indexOf(static_cast<Tile *>(childAt(point.toPoint())));
        const int a = drag.source;
        const bool adjacent = hit >= 0 && qAbs(hit / cols - a / cols) + qAbs(hit % cols - a % cols) == 1;
        drag.target = drag.active && adjacent ? hit : -1;
        if (drag.active)
            status->setText(adjacent ? tr("松开交换，拖回原格取消") : tr("拖到相邻格，Esc 取消"));
        if (release) {
            const Drag done = drag;
            const Preview shown = preview;
            cancelDrag();
            if (done.target >= 0) {
                resetPreview();
                const bool turned = shown.progress > 0 && shown.other != done.target;
                drop(a, done.target, turned ? 0. : shown.progress);
                // 快速改向后立即松开，保留上一帧的位置，在交换开头收回旧邻格。
                if (turned && !frames.isEmpty())
                    preview = shown;
            }
            else if (!done.active && hit == a)
                tile->click();
        }
        else if (drag.active) {
            // 尚未越过格线也可以预览，但只有真正落入相邻格才允许交换。
            int other = drag.target;
            if (hit == a) {
                const bool horizontal = qAbs(drag.offset.x()) > qAbs(drag.offset.y());
                const int dx = horizontal ? (drag.offset.x() > 0 ? 1 : -1) : 0;
                const int dy = horizontal ? 0 : (drag.offset.y() > 0 ? 1 : -1);
                if (a % cols + dx >= 0 && a % cols + dx < cols && a / cols + dy >= 0 && a / cols + dy < rows)
                    other = a + dy * cols + dx;
            }
            qreal goal = 0;
            if (other >= 0) {
                const QPointF axis = tiles[other]->pos() - tile->pos();
                const qreal distance = QPointF::dotProduct(drag.offset, axis) / side;
                goal = qBound(0., (distance - threshold * .5) / (side - threshold * .5), .92);
            }
            aimPreview(other, goal);
            update();
        }
        return true;
    }

    void resizeEvent(QResizeEvent *) override
    {
        cancelDrag();
        resetPreview();
        const int size = qMin((width() - 24) / cols, (height() - 24) / rows);
        const QPoint origin((width() - size * cols) / 2, (height() - size * rows) / 2);
        for (int i = 0; i < tiles.size(); ++i)
            tiles[i]->setGeometry(
                QRect(origin + QPoint(i % cols * size, i / cols * size), QSize(size, size)));
    }

    void paintEvent(QPaintEvent *) override
    {
        if (current.isEmpty())
            return;
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        const QRectF bounds = tiles.first()->geometry().united(tiles.last()->geometry());
        const int side = tiles.first()->width();
        const qreal ratio = devicePixelRatioF();
        if (grid.size() != size() * ratio || grid.devicePixelRatio() != ratio) {
            grid = QPixmap(size() * ratio);
            grid.setDevicePixelRatio(ratio);
            grid.fill(Qt::transparent);
            QPainter brush(&grid);
            brush.setRenderHint(QPainter::Antialiasing);
            SpaceArt::drawGrid(brush, bounds, rows, cols);
        }
        p.drawPixmap(0, 0, grid);
        p.setPen(Qt::NoPen);
        p.setClipRect(bounds);
        auto center = [&](int i) { return QRectF(tiles[i]->geometry()).center(); };
        auto draw = [&](int gem, QPointF pos, qreal scale = 1.) {
            if (gem <= 0 || gem > Game::Orb || scale <= 0)
                return;
            const qreal half = side * .485 * scale;
            p.drawPixmap(
                QRectF(pos.x() - half, pos.y() - half, 2 * half, 2 * half), art[gem], art[gem].rect());
        };
        auto drawSwap = [&](const Gems &gems, int a, int b, qreal t) {
            for (int i = 0; i < gems.size(); ++i)
                if (i != a && i != b)
                    draw(gems[i], center(i));
            // 纵向、横向分量在两端的速度都为零，反向播放时沿原弧线回弹。
            const QPointF delta = center(b) - center(a);
            const qreal lift = 4 * t * (1 - t);
            const QPointF offset = delta * (t * t * (3 - 2 * t))
                + QPointF(-delta.y(), delta.x()) * (.32 * lift * lift);
            draw(gems[b], center(b) - offset);
            draw(gems[a], center(a) + offset);
        };
        if (step == 0 && drag.target >= 0) {
            p.setPen(QPen(QColor("#6bfff4"), 2));
            p.setBrush(QColor(48, 234, 255, 44));
            p.drawRoundedRect(QRectF(tiles[drag.target]->geometry()).adjusted(2, 2, -2, -2), 6, 6);
        }
        if (step == 0 && preview.progress > 0) {
            drawSwap(current, preview.source, preview.other, preview.progress);
            return;
        }
        if (step == 0) {
            for (int i = 0; i < current.size(); ++i)
                draw(current[i], center(i));
            p.save();
            for (int i = 0; i < current.size(); ++i) {
                if (!ice[i]) continue;
                auto cell = QRectF(tiles[i]->geometry()).adjusted(2,2,-2,-2);
                p.setPen(QPen(QColor("#adfaff"), 2));
                p.setBrush(QColor(99,226,255,94));
                p.drawRoundedRect(cell, 6,6);
                p.drawLine(cell.topLeft()+QPointF(4,side*.36),cell.topLeft()+QPointF(side*.36,4));
                p.drawText(cell.adjusted(1,0,-2,0),Qt::AlignRight|Qt::AlignBottom,"❄");
            }
            p.restore();
            // 淡青底色标记预测会消除的格子，金色虚线保留给交换点。
            p.setPen(QPen(QColor("#69f2db"), 2));
            p.setBrush(QColor(78, 241, 218, 48));
            for (int i : hits)
                p.drawRoundedRect(QRectF(tiles[i]->geometry()).adjusted(4,4,-4,-4), 7, 7);
            if (targeting != Game::NoTool) {
                QColor tint = ToolColors[targeting];
                p.setPen(QPen(tint, 1.8));
                tint.setAlpha(48);
                p.setBrush(tint);
                for (int i : highlighted)
                    p.drawRoundedRect(QRectF(tiles[i]->geometry()).adjusted(2,2,-2,-2), 5, 5);
            }
            return;
        }
        const auto &from = frames[step - 1].gems;
        const auto &to = frames[step].gems;
        const auto phase = frames[step].phase;
        const qreal t = progress;
        if (phase == Phase::Convert) {
            for (int i = 0; i < from.size(); ++i) {
                if (i != first) {
                    draw(from[i], center(i));
                    continue;
                }
                SpaceArt::burst(p, center(i), side, Game::Orb, t);
                draw(from[i], center(i), 1 - 2 * t);
                draw(to[i], center(i), 1 - std::pow(1 - t, 3));
            }
            return;
        }
        if (phase == Phase::Power) {
            const auto &cleared = frames[step + 1].gems;
            const qreal flash = 4 * t * (1 - t);
            for (int i = 0; i < from.size(); ++i) {
                draw(from[i], center(i), cleared[i] ? 1. : 1. + flash * .14);
                if (!cleared[i]) {
                    p.setPen(QPen(ToolColors[fired], 1 + flash * 2));
                    p.setBrush(Qt::NoBrush);
                    const qreal radius = side * (.16 + .31 * t);
                    p.drawEllipse(center(i), radius, radius);
                }
            }
            return;
        }
        if (phase == Phase::Swap || phase == Phase::Rebound) {
            const qreal turn = phase == Phase::Swap ? .4 * preview.progress : 0.;
            if (t < turn)
                drawSwap(frames.first().gems, first, preview.other, preview.progress * (1 - t / turn));
            else
                drawSwap(frames.first().gems, first, second,
                    phase == Phase::Swap ? (t - turn) / (1 - turn) : 1 - t);
            return;
        }
        if (phase == Phase::Fall) {
            const auto &pins = frames[step].pins;
            // 从列底逆推来源。越过顶端的负行号代表从盘外落入的新宝石。
            for (int col = 0; col < cols; ++col) {
                int src = rows - 1;
                for (int row = rows - 1; row >= 0; --row) {
                    const int i = row * cols + col;
                    if (pins[i])
                        continue;
                    while (src >= 0 && (!from[src * cols + col] || pins[src * cols + col]))
                        --src;
                    draw(to[i], center(i) + QPointF(0, (src - row) * side * (1 - t * t)));
                    --src;
                }
            }
            for (int i = 0; i < to.size(); ++i)
                if (pins[i])
                    draw(to[i], center(i));
            return;
        }
        if (phase == Phase::Clear && step == 2 && fired == Game::NoTool
            && (from[first] == Game::Orb || from[second] == Game::Orb)) {
            const int orb = from[first] == Game::Orb ? first : second;
            p.save();
            p.setOpacity(.8 * (1 - t));
            for (int i = 0; i < from.size(); ++i) {
                if (to[i] || i == orb)
                    continue;
                p.setPen(QPen(QColor::fromHsv(i * 47 % 360, 130, 255), side * .045));
                const auto tip = center(orb) + (center(i) - center(orb)) * qMin(1., 2.5 * t);
                p.drawLine(center(orb), tip);
                p.setBrush(Qt::white);
                p.drawEllipse(tip, side*.09, side*.09);
                p.setPen(QPen(Qt::white, 1.2));
                p.drawLine(center(orb), tip);
            }
            p.restore();
        }
        for (int i = 0; i < from.size(); ++i) {
            const auto pos = center(i);
            if (phase == Phase::Clear && to[i] == Game::Orb && from[i] != Game::Orb) {
                SpaceArt::burst(p, pos, side, Game::Orb, t);
                draw(from[i], pos, 1 - 2 * t);
                draw(Game::Orb, pos, t * (2 - t));
            }
            else if (phase == Phase::Clear && !to[i]) {
                SpaceArt::burst(p, pos, side, from[i], t);
                draw(from[i], pos, 1 - t * t);
            }
            else if (phase == Phase::Shuffle) {
                draw(t < .5 ? from[i] : to[i], pos, std::abs(2 * t - 1));
            }
            else {
                draw(from[i], pos);
            }
        }
        // 按本轮空位的中心绘制得分。动画取分数差，绝不再次计分。
        if (phase == Phase::Clear) {
            QPointF anchor;
            int count = 0;
            for (int i = 0; i < to.size(); ++i) {
                if (!to[i] || from[i] != to[i]) {
                    anchor += center(i);
                    ++count;
                }
            }
            if (!count) return;
            anchor /= count;
            const int round = step / 2;
            const QColor tone = round == 1 ? "#77f6df" : round == 2 ? "#ffdf74" : "#ffc1ff";
            const auto delta = frames[step].score - frames[step - 1].score;
            const QString text = round == 1 ? QString("+%1").arg(delta)
                : QString("×%1   +%2").arg(round).arg(delta);
            QFont font("Segoe UI");
            font.setBold(true);
            font.setPixelSize(qBound(12, side / 2, 23));
            while (font.pixelSize() > 9 && QFontMetrics(font).horizontalAdvance(text) + 20 > bounds.width())
                font.setPixelSize(font.pixelSize() - 1);
            p.setFont(font);
            const qreal w = p.fontMetrics().horizontalAdvance(text) + 20;
            const qreal h = p.fontMetrics().height() + 8;
            anchor.setX(qBound(bounds.left()+w/2, anchor.x(), bounds.right()-w/2));
            anchor.setY(qBound(bounds.top()+h/2, anchor.y() + side*(.28-.65*t), bounds.bottom()-h/2));
            p.setOpacity(qMin(1., (1.-t)*5));
            p.setBrush(tone);
            for (int i = 0; i < 12; ++i) {
                const double angle = i * 3.14159265 / 6;
                p.drawEllipse(anchor + QPointF(std::cos(angle)*(w/2+side*t),
                    std::sin(angle)*(h/2+side*t)), 2.5, 2.5);
            }
            const QRectF pill(anchor.x()-w/2, anchor.y()-h/2, w, h);
            p.setPen(QPen(tone, 1.5));
            p.setBrush(QColor("#101c38"));
            p.drawRoundedRect(pill, h/2, h/2);
            p.drawText(pill, Qt::AlignCenter, text);
            if (count >= 5 || round >= 2) {
                SpaceArt::praise(p, bounds, anchor, round, count, t);
            }
        }
    }
};

// 布局与窗口同寿命，提示标记和播放进度均属于视图，不写入撤销快照。
class MissionPanel final : public QWidget {
    int gems = 0, target = 1, broken = 0, total = 1;

public:
    explicit MissionPanel(QWidget *parent) : QWidget(parent) {
        setObjectName("missionProgress");
        setFixedHeight(78);
    }

    void setProgress(int cleared, int required, int remaining, int iceCount) {
        gems = cleared;
        target = required;
        total = iceCount;
        broken = total - remaining;
        setAccessibleName(tr("消除宝石 %1/%2，击碎冰层 %3/%4")
            .arg(gems).arg(target).arg(broken).arg(total));
        update();
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient sky(0,0,width(),height());
        sky.setColorAt(0,QColor("#102b4b"));
        sky.setColorAt(1,QColor("#231e4c"));
        p.setPen(QColor("#416493"));
        p.setBrush(sky);
        p.drawRoundedRect(rect().adjusted(1,1,-1,-1),13,13);
        auto row = [&](int y, const QString &name, int value, int limit, QColor tint) {
            const int percent = qMin(value,limit)*100/limit;
            const bool done = value >= limit;
            if (done) tint = QColor("#79ffbc");
            QFont face("Microsoft YaHei UI");
            face.setBold(true);
            face.setPixelSize(width()<420 ? 16 : 18);
            p.setFont(face);
            p.setPen(tint);
            p.drawText(QRect(13,y-17,82,34),Qt::AlignVCenter,name);
            p.setPen(Qt::white);
            p.drawText(QRect(93,y-17,76,34),Qt::AlignCenter,
                QString("%1 / %2").arg(value).arg(limit));
            p.setPen(tint);
            p.drawText(QRect(width()-83,y-17,70,34),Qt::AlignRight|Qt::AlignVCenter,
                done ? tr("已达成") : QString("%1%").arg(percent));
            const QRectF track(180,y-5,width()-269,10);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#09162e"));
            p.drawRoundedRect(track,5,5);
            if (!percent) return;
            QLinearGradient glow(track.topLeft(),track.topRight());
            glow.setColorAt(0,tint.darker(165));
            glow.setColorAt(1,tint.lighter(120));
            p.setBrush(glow);
            p.drawRoundedRect(QRectF(track.x(),track.y(),track.width()*percent/100.,10),5,5);
        };
        row(21,tr("消除宝石"),gems,target,QColor("#ffda80"));
        row(57,tr("击碎冰层"),broken,total,QColor("#74ebff"));
    }
};

class GameView final : public QVBoxLayout {
public:
    QLabel *status;
    Announcer *assistant;
    Board *board;
    QPushButton *replay;
    QComboBox *speed;
    QPushButton *hint;
    QPushButton *restart, *mode;
    QLabel *goal;
    MissionPanel *progress;
    ToolButton *tools[Game::NoTool];
    QVariantAnimation *timeline;

    GameView(QWidget *parent, int rows, int cols, QLabel *score, QPushButton *undo)
        : QVBoxLayout(parent)
        , status(new QLabel(parent))
        , assistant(new Announcer(status, parent))
        , board(new Board(rows, cols, status, parent))
        , hint(new SpaceArt::Command("提示", parent))
        , restart(new SpaceArt::Command("重新开始", parent))
        , timeline(new QVariantAnimation(parent))
    {
        setContentsMargins(0, 0, 0, 0);
        auto *sky = new SpaceArt::Sky(parent);
        addWidget(sky);
        auto *content = new QVBoxLayout(sky);
        content->setContentsMargins(16, 12, 16, 18);
        content->setSpacing(5);
        parent->setWindowIcon(QIcon(SpaceArt::emblem()));
        parent->setObjectName("jewelMatch");
        parent->setStyleSheet(R"(
            QLabel { color: #f4f8ff; font: 14px "Microsoft YaHei UI"; }
            QLabel#title { font-size: 25px; font-weight: 700; letter-spacing: 1px; }
            QLabel#caption { color: #74edff; font: bold 11px "Segoe UI"; letter-spacing: 4px; }
            QLabel#score { color: #affbff; font: bold 34px "Bahnschrift"; }
            QLabel#scoreTitle { color: #bdcff4; font-size: 15px; letter-spacing: 2px; }
            QLabel#status { color: #d1e3ff; font-size: 14px; font-weight: 600; }
            QPushButton[command="true"] { font: bold 15px "Microsoft YaHei UI"; }
        )");
        auto *head = new QHBoxLayout;
        head->setContentsMargins(1, 0, 9, 0);
        head->setSpacing(7);
        auto *logo = new QLabel(sky);
        logo->setPixmap(SpaceArt::emblem());
        head->addWidget(logo);
        auto *brand = new QVBoxLayout;
        brand->setSpacing(0);
        auto *title = new QLabel("宝石消消乐", sky);
        auto *caption = new QLabel("JEWEL MATCH", sky);
        title->setObjectName("title");
        caption->setObjectName("caption");
        brand->addWidget(title);
        brand->addWidget(caption);
        head->addLayout(brand);
        head->addStretch();
        auto *points = new QVBoxLayout;
        points->setSpacing(0);
        auto *label = new QLabel("当前得分", sky);
        label->setObjectName("scoreTitle");
        score->setObjectName("score");
        score->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        score->ensurePolished();
        score->setMinimumWidth(qMax(100, score->fontMetrics().horizontalAdvance("8888")));
        points->addWidget(label, 0, Qt::AlignRight);
        points->addWidget(score);
        head->addLayout(points);
        content->addLayout(head);
        auto *mission = new QHBoxLayout;
        mode = new QPushButton(parent);
        mode->setStyleSheet("QPushButton{background:#244273;color:#98faff;border:1px solid #529ad1;border-radius:8px;padding:5px;font:bold 16px 'Microsoft YaHei UI'}");
        goal = new QLabel(parent);
        goal->setAlignment(Qt::AlignCenter);
        mission->addWidget(mode);
        mission->addWidget(goal,1);
        auto *wall = new QPushButton("★ 成就墙",parent);
        wall->setStyleSheet("color:#ffdf95;background:#352d5e;border:1px solid #9473ae;border-radius:8px;padding:5px;font:bold 16px 'Microsoft YaHei UI';");
        QObject::connect(wall,&QPushButton::clicked,parent,[parent]{ showMedals(parent); });
        mission->addWidget(wall);
        QObject::connect(timeline,&QVariantAnimation::stateChanged,wall,
            [wall](QAbstractAnimation::State state){ wall->setEnabled(state==QAbstractAnimation::Stopped); });
        content->addLayout(mission);
        progress = new MissionPanel(sky);
        content->addWidget(progress);
        content->addWidget(board, 1);
        auto *belt = new QHBoxLayout;
        belt->setContentsMargins(3, 0, 3, 0);
        belt->setSpacing(6);
        for (int i = 0; i < Game::NoTool; ++i) {
            tools[i] = new ToolButton(Game::Tool(i), sky);
            belt->addWidget(tools[i], 1);
        }
        content->addLayout(belt);
        content->addWidget(assistant);
        replay = assistant->findChild<QPushButton *>("replay");
        speed = assistant->findChild<QComboBox *>("speed");
        hint->setToolTip(tr("金框标出推荐交换，青色标出首轮消除范围"));
        auto *commands = new QHBoxLayout;
        commands->setContentsMargins(3, 0, 3, 0);
        commands->setSpacing(10);
        hint->setObjectName("hint");
        undo->setObjectName("undo");
        restart->setObjectName("restart");
        for (auto *btn : { hint, undo, restart }) {
            btn->setProperty("command", true);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setIcon(actionIcon(btn->objectName()));
            btn->setIconSize(QSize(20, 20));
            btn->setFixedHeight(46);
            btn->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            commands->addWidget(btn, 1);
        }
        content->addLayout(commands);
        const int side = qBound(24, (parent->screen()->availableGeometry().height() - 400) / rows, 66);
        undo->ensurePolished();
        const int commandWidth = undo->fontMetrics().horizontalAdvance(tr("撤销 (32)")) + 32;
        parent->setMinimumWidth(qMax(384, 3 * commandWidth + 58));
        parent->resize(cols * side + 56, rows * side + 348);
    }

    void showHint(int moves, int a, int b, bool five = false)
    {
        for (int i : { a, b }) {
            board->tiles[i]->setProperty("hinted", true);
            board->tiles[i]->update();
        }
        const QString direction = b == a + 1 ? tr("向右") : tr("向下");
        QString text = tr("%1 步可选 · %2行%3列%4").arg(moves).arg(a / board->cols + 1).arg(a % board->cols + 1).arg(direction);
        if (five) text += tr("五连");
        else if (board->current[a] == Game::Orb || board->current[b] == Game::Orb) text += tr("清色");
        text += tr(" +%1").arg(board->hits.size() * 10);
        assistant->announce(text, Announcer::Hint);
    }
};

Gems copyGems(const int (&data)[Game::MaxSize][Game::MaxSize], int rows, int cols)
{
    Gems result;
    result.reserve(rows * cols);
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c)
            result.append(data[r][c]);
    return result;
}
} // namespace

Game::Game(QWidget *parent)
    : Game(DefaultSize, DefaultSize, parent)
{
}

Game::Game(int rows, int cols, QWidget *parent)
    : QWidget(parent)
    , rows_(qBound(3, rows, MaxSize))
    , cols_(qBound(3, cols, MaxSize))
{
    scoreLabel_ = new QLabel(this);
    undoButton_ = new SpaceArt::Command(this);
    auto *ui = new GameView(this, rows_, cols_, scoreLabel_, undoButton_);
    auto *board = ui->board;
    connect(ui->mode, &QPushButton::clicked, this, [this] {
        if (state_ != State::Ready) return;
#ifdef JEWEL_GAMEPLAY_TEST
        QSettings save(QSettings::IniFormat,QSettings::UserScope,"JewelMatch","Journey");
#else
        QSettings save("JewelMatch","Journey");
#endif
        stage_.id = stage_.id ? 0 : qBound(1,save.value("next",1).toInt(),10);
        bonus_ = qBound(-1,save.value("reward",-1).toInt(),int(NoTool)+1);
        const auto previous = grab();
        newGame();
        dissolve(this,previous);
    });
    board->targets = [this](int index) {
        Marks mask{};
        SeqList<int> result;
        if (markTool(armed_, { index / cols_, index % cols_ }, mask))
            for (int r = 0; r < rows_; ++r)
                for (int c = 0; c < cols_; ++c)
                    if (mask[r][c])
                        result.append(r * cols_ + c);
        return result;
    };
    for (auto *button : ui->tools) {
        connect(button, &QPushButton::clicked, this, [this, button] {
            if (state_ != State::Ready || inventory_[button->tool] <= 0)
                return;
            selected_ = { -1, -1 };
            armed_ = armed_ == button->tool ? NoTool : button->tool;
            refreshBoard();
        });
    }
    auto *cancelTool = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(cancelTool, &QShortcut::activated, this, [this, board] {
        if (state_ != State::Ready)
            return;
        board->cancelDrag();
        if (armed_ != NoTool) {
            armed_ = NoTool;
            refreshBoard();
        }
    });
    board->drop = [this, ui](int a, int b, qreal fraction) {
        if (state_ != State::Ready)
            return;
        selected_ = { a / cols_, a % cols_ };
        onCellClicked({ b / cols_, b % cols_ });
        // 继续播放拖动预览剩余的交换过程，回合只结算一次。
        if (ui->timeline->state() == QAbstractAnimation::Running) {
            ui->timeline->setCurrentTime(qRound(SwapMs * fraction));
        }
    };
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            auto *tile = board->tiles[r * cols_ + c];
            buttons_[r][c] = tile;
            connect(tile, &QPushButton::clicked, this, [this, r, c] { onCellClicked({ r, c }); });
        }
    }
    connect(ui->restart, &QPushButton::clicked, this, [this, ui] {
        const auto previous = grab();
        newGame();
        dissolve(this,previous);
        ui->assistant->announce(tr("新棋盘准备好了！"), Announcer::Happy);
    });
    connect(undoButton_, &QPushButton::clicked, this, [this, ui] {
        ui->board->saved.clear();
        undo();
        ui->assistant->announce(tr("已撤销，当前 %1 分").arg(score_));
    });
    connect(ui->hint, &QPushButton::clicked, this, [this, ui] {
        if (state_ != State::Ready)
            return;
        armed_ = NoTool;
        selected_ = { -1, -1 };
        refreshBoard();
        // 每对邻格只试一次。先恢复盘面，再按首轮去重数量比较，同分保留先发现者。
        int moves = 0, first = -1, second = -1;
        bool bestFive = false;
        auto check = [&](int r, int c, int y, int x) {
            int &a = board_[r][c], &b = board_[y][x];
            if (!a || !b || a == b) return;
            bool marked[MaxSize][MaxSize]{};
            qSwap(a, b);
            bool five = false;
            if (a == Orb || b == Orb) {
                const int color = a == Orb ? b : a;
                for (int i = 0; i < rows_; ++i)
                    for (int j = 0; j < cols_; ++j)
                        marked[i][j] = board_[i][j] == color;
                marked[r][c] = marked[y][x] = true;
            } else {
                if (!findMatches(marked) || (!marked[r][c] && !marked[y][x])) {
                    qSwap(a, b);
                    return;
                }
                five = countFives() > 0;
            }
            qSwap(a, b);
            ++moves;
            SeqList<int> hits;
            for (int i = 0; i < rows_; ++i)
                for (int j = 0; j < cols_; ++j)
                    if (marked[i][j]) hits.append(i * cols_ + j);
            if (hits.size() > ui->board->hits.size() || (hits.size() == ui->board->hits.size() && five && !bestFive)) {
                bestFive = five;
                ui->board->hits = hits;
                first = r * cols_ + c;
                second = y * cols_ + x;
            }
        };
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c) {
                if (c + 1 < cols_) check(r,c,r,c+1);
                if (r + 1 < rows_) check(r,c,r+1,c);
            }
        if (!moves) {
            ui->status->setText("当前没有可用提示");
            return;
        }
        ui->showHint(moves, first, second, bestFive);
        ui->board->update();
    });
    // 只读取帧，不进入交换、补充或快照逻辑。
    connect(ui->replay, &QPushButton::clicked, this, [this, ui, board] {
        if (state_ != State::Ready || board->saved.isEmpty()) return;
        armed_ = NoTool;
        selected_ = {-1, -1};
        refreshBoard();
        board->frames = board->saved;
        board->first = board->savedFirst;
        board->second = board->savedSecond;
        board->fired = board->savedTool;
        scoreLabel_->setText(QString::number(board->frames.first().score));
        playFrames(true);
    });
    // 时间轴只播放记录，绝不再次调用 trySwap 或生成随机宝石。
    connect(ui->timeline, &QVariantAnimation::valueChanged, this, [this, ui, board](const QVariant &v) {
        if (ui->timeline->state() != QAbstractAnimation::Running)
            return;
        const qreal value = v.toReal();
        const int step = qMin(int(value) + 1, int(board->frames.size()) - 1);
        if (step <= 0)
            return;
        if (step != board->step) {
            const auto &frame = board->frames[step];
            const int round = step / 2;
            state_ = step == 1 ? State::Swapping : State::Resolving;
            switch (frame.phase) {
            case Phase::Clear: {
                // 直接读取上一帧累计值，即使播放跳帧也能显示正确的起始分。
                const auto previous = board->frames[step - 1].score;
                const auto delta = frame.score - previous;
                scoreLabel_->setText(QString::number(previous));
                ui->status->setText(board->replaying
                    ? tr("回放 %1 × %2 × %3 = %4")
                        .arg(delta / PointsPerGem / round).arg(PointsPerGem).arg(round).arg(delta)
                    : tr("第 %1 轮消除   +%2 分").arg(round).arg(delta));
                break;
            }
            case Phase::Fall:
                scoreLabel_->setText(QString::number(frame.score));
                break;
            case Phase::Shuffle:
                ui->status->setText("没有可走的步，正在洗牌");
                break;
            case Phase::Rebound:
                ui->status->setText("未能消除，已换回原位");
                break;
            default:
                break;
            }
        }
        board->step = step;
        board->progress = value - (step - 1);
        board->update();
    });
    connect(ui->timeline, &QVariantAnimation::finished, this, [this, ui, board] {
        const qint64 gain = score_ - board->frames.first().score;
        const bool shuffled = board->frames.last().phase == Phase::Shuffle;
        const int rounds = (board->frames.size() - 2) / 2;
        const bool wasReplay = board->replaying;
        board->replaying = false;
        board->step = 0;
        board->frames.clear();
        state_ = State::Ready;
        refreshBoard();
        board->tiles[board->second]->setFocus(Qt::OtherFocusReason);
        if (wasReplay) {
            ui->assistant->announce(tr("回放结束 · 本回合 +%1 分").arg(gain), Announcer::Happy);
            return;
        }
        if (stage_.id && (stage_.won() || stage_.used >= 16 + extra_)) {
            // 先退出动画计时器回调，再启动结算窗口的事件循环。
            // 否则 Qt 动画时钟无法推进，透明弹窗会一直拦截棋盘输入。
            state_ = State::Resolving;
            refreshBoard();
            QTimer::singleShot(0, this, [this] {
                state_ = State::Ready;
                if (isVisible()) finishStage();
            });
            return;
        }
        if (board->fired == Rainbow) {
            ui->assistant->announce(tr("彩虹球就位！交换可消除全盘同色宝石"), Announcer::Happy);
            return;
        }
        if (board->earned > 0) {
            QString text = tr("五连！生成 %1 颗彩虹球，+%2 分").arg(board->earned).arg(gain);
            if (rounds > 1)
                text = tr("%1 连消 · 彩虹球×%2 +%3分").arg(rounds).arg(board->earned).arg(gain);
            ui->assistant->announce(text, Announcer::Combo);
            return;
        }
        if (!gain) {
            ui->assistant->announce(tr("没能连成三颗，换个方向试试！"), Announcer::Retry);
            return;
        }
        QString message = rounds > 1 ? tr("%1 连消 +%2 分").arg(rounds).arg(gain)
                                     : tr("消除成功！获得 %1 分").arg(gain);
        if (shuffled)
            message += tr("，已洗牌");
        ui->assistant->announce(message, rounds > 1 ? Announcer::Combo : Announcer::Happy);
    });
    newGame();
}

void Game::onCellClicked(Cell cell)
{
    if (state_ != State::Ready)
        return;
    const int distance = qAbs(selected_.row - cell.row) + qAbs(selected_.col - cell.col);
    if (armed_ == NoTool && (selected_.row < 0 || distance != 1)) {
        selected_ = distance == 0 ? Cell { -1, -1 } : cell;
        refreshBoard();
        return;
    }

    const Tool fired = armed_;
    if (fired == Rainbow && board_[cell.row][cell.col] == Orb) {
        refreshBoard();
        static_cast<GameView *>(layout())->assistant->announce(tr("这里已有彩虹球，请选普通宝石"), Announcer::Hint);
        return;
    }
    const Cell first = fired == NoTool ? selected_ : cell;
    armed_ = NoTool;
    selected_ = { -1, -1 };
    // 隐藏窗口无需动画，保持原有的同步调用约定。
    if (!isVisible()) {
        if (fired == NoTool)
            trySwap(first, cell);
        else
            useTool(fired, cell);
        refreshBoard();
        return;
    }
    auto *ui = static_cast<GameView *>(layout());
    auto *board = ui->board;
    refreshBoard();
    board->first = first.row * cols_ + first.col;
    board->second = cell.row * cols_ + cell.col;
    board->fired = fired;
    auto swapped = board->current;
    swapped.swapItemsAt(board->first, board->second);
    board->frames = { { board->current, score_, Phase::Start },
        { swapped, score_, fired == NoTool ? Phase::Swap : Phase::Power } };
    board->recording = true;
    if (fired == NoTool)
        trySwap(first, cell);
    else
        useTool(fired, cell);
    board->recording = false;
    board->earned = int(board->frames.last().pins.count());

    if (fired == Rainbow && board_[cell.row][cell.col] == Orb) {
        board->frames[1] = { copyGems(board_, rows_, cols_), score_, Phase::Convert };
    }
    else if (score_ == board->frames.first().score) {
        if (fired != NoTool) {
            board->frames.clear();
            refreshBoard();
            ui->assistant->announce(tr("道具未生效，次数已保留"), Announcer::Retry);
            return;
        }
        // 无效交换或整个回合回滚，丢弃中间盘面。
        board->earned = 0;
        board->frames.resize(2);
        board->frames.append({ board->current, score_, Phase::Rebound });
    }
    else {
        const auto finalGems = copyGems(board_, rows_, cols_);
        if (board->frames.last().gems != finalGems)
            board->frames.append({ finalGems, score_, Phase::Shuffle });
    }
    if (board->frames.last().phase != Phase::Rebound) {
        board->saved = board->frames;
        board->savedFirst = board->first;
        board->savedSecond = board->second;
        board->savedTool = fired;
    }
    playFrames(false);
}

void Game::playFrames(bool replay)
{
    auto *ui = static_cast<GameView *>(layout());
    auto *board = ui->board;
    board->replaying = replay;
    state_ = State::Swapping;
    ui->mode->setEnabled(false);
    ui->replay->setEnabled(false);
    ui->speed->setEnabled(false);
    board->setEnabled(false);
    ui->hint->setEnabled(false);
    ui->restart->setEnabled(false);
    undoButton_->setEnabled(false);
    for (auto *button : ui->tools)
        button->setEnabled(false);
    const Tool fired = board->fired;
    ui->assistant->announce(fired == NoTool ? tr("正在交换")
                                            : tr("%1启动！").arg(QString::fromUtf8(ToolNames[fired])));
    const int stages = board->frames.size() - 1;
    // 只延长出现艺术字的消除帧，交换和下落保持原速。
    SeqList<int> ends{0, SwapMs};
    for (int i=2; i<=stages; ++i) {
        const auto &frame = board->frames[i];
        const bool praise = frame.phase == Phase::Clear &&
            (i >= 4 || frame.score - board->frames[i-1].score >= 50);
        const int ms = frame.phase == Phase::Rebound ? ReboundMs : praise ? 580 : StageMs;
        ends.append(ends.last()+ms);
    }
    const int duration = qMin(ends.last(),5000);
    if (replay) ui->assistant->announce(tr("正在回放"));
    const double rate = replay ? ui->speed->currentData().toDouble() : 1.;
    ui->timeline->setDuration(int(duration / rate));
    QVariantAnimation::KeyValues keys;
    for (int i=0;i<=stages;++i)
        keys.append({double(ends[i])/ends.last(),double(i)});
    ui->timeline->setKeyValues(keys);
    ui->timeline->start();
}

void Game::refreshBoard(const Pins &pins)
{
    auto *ui = static_cast<GameView *>(layout());
    auto *board = ui->board;
    if (board->recording) {
        if (state_ == State::Resolving) {
            const auto phase = board->frames.last().phase == Phase::Clear ? Phase::Fall : Phase::Clear;
            board->frames.append({ copyGems(board_, rows_, cols_), score_, phase, pins });
        }
        return;
    }
    if (ui->timeline->state() == QAbstractAnimation::Running)
        return;
    const bool ready = state_ == State::Ready;
    board->cancelDrag();
    board->resetPreview();
    board->ice = stage_.ice;
    ui->mode->setEnabled(ready);
    ui->mode->setText(stage_.id ? tr("返回自由") : tr("进入闯关"));
    const int left = 16 + extra_ - stage_.used;
    ui->goal->setStyleSheet("font:bold 18px 'Microsoft YaHei UI';color:#f6fbff;");
    ui->goal->setText(stage_.id
        ? tr("第 %1 关　<span style='color:%2'>剩余 %3 步</span>")
            .arg(stage_.id).arg(left <= 3 ? "#ff9582" : "#ffe497").arg(left)
        : tr("自由模式"));
    ui->progress->setVisible(stage_.id != 0);
    if (stage_.id)
        ui->progress->setProgress(stage_.cleared,stage_.target(),int(stage_.ice.count()),stage_.id+1);
    board->targeting = armed_;
    board->highlighted.clear();
    for (auto *button : ui->tools)
        button->setStock(inventory_[button->tool], ready, armed_ == button->tool);
    board->hits.clear();
    board->current = copyGems(board_, rows_, cols_);
    if (undoStack_.empty() || (!board->saved.isEmpty() && (board->saved.last().score != score_
        || board->saved.last().gems != board->current)))
        board->saved.clear();
    ui->replay->setEnabled(ready && !board->saved.isEmpty());
    ui->speed->setEnabled(ready);
    board->setEnabled(ready);
    ui->hint->setEnabled(ready);
    ui->restart->setEnabled(ready || state_ == State::GameOver);
    scoreLabel_->setText(QString::number(score_));
    undoButton_->setText(stage_.id ? tr("撤销 %1 次").arg(rewind_) : tr("撤销 (%1)").arg(undoStack_.size()));
    undoButton_->setEnabled(ready && (!stage_.id || rewind_) && !undoStack_.empty());
    if (armed_ != NoTool)
        ui->assistant->announce(QString::fromUtf8(ToolHelp[armed_]) + tr(" · Esc 取消"), Announcer::Hint);
    else if (selected_.row >= 0 && board_[selected_.row][selected_.col] == Orb)
        ui->status->setText(tr("交换相邻宝石，清除全盘同色宝石"));
    else
        ui->status->setText(selected_.row < 0 ? tr("横竖三连消除，五连生成彩虹球")
                                              : tr("点相邻格交换，点原格取消"));
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c) {
            auto *tile = buttons_[r][c];
            tile->setProperty("hinted", false);
            tile->setChecked(r == selected_.row && c == selected_.col);
            const int gem = board_[r][c];
            const auto name = gem >= 0 && gem <= Orb ? QString::fromUtf8(GemNames[gem]) : tr("未知宝石");
            tile->setAccessibleName(tr("第 %1 行第 %2 列，%3").arg(r + 1).arg(c + 1).arg(name));
        }
    board->update();
}

namespace {
class StageResult final : public StarDialog {
    const bool won;
    const QPixmap emblem;
    qreal phase = 0;
public:
    StageResult(QWidget *parent, bool success)
        : StarDialog(parent, Qt::Dialog | Qt::FramelessWindowHint),
          won(success), emblem(SpaceArt::gem(success ? 4 : 1)) {
        setAttribute(Qt::WA_TranslucentBackground);
        setWindowTitle(won ? tr("挑战成功") : tr("步数用完"));
        setFixedWidth(374);
        auto *animation = new QVariantAnimation(this);
        animation->setDuration(800);
        animation->setStartValue(0.);
        animation->setEndValue(1.);
        connect(animation,&QVariantAnimation::valueChanged,this,[this](const QVariant &v){
            phase = v.toReal();
            update();
        });
        animation->start();
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        QLinearGradient night(0,0,0,height());
        night.setColorAt(0,QColor("#34366f"));
        night.setColorAt(.55,QColor("#152548"));
        night.setColorAt(1,QColor("#0c1733"));
        p.setPen(QPen(QColor("#83cfe8"),1.5));
        p.setBrush(night);
        p.drawRoundedRect(rect().adjusted(2,2,-2,-2),26,26);
        p.translate(width()/2,68);
        QRadialGradient halo(0,0,68);
        halo.setColorAt(0,won ? QColor(255,192,63,155) : QColor(55,208,255,185));
        halo.setColorAt(1,Qt::transparent);
        p.setPen(Qt::NoPen);
        p.setBrush(halo);
        p.drawEllipse(QPointF(),68,68);
        p.save();
        p.rotate(-12);
        p.setPen(QPen(QColor(145,217,255,145),1.4));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(),109,23);
        p.restore();
        for (int i=0;i<20;++i) {
            const double a = i*.314159;
            const double r = .5+.5*phase+(i%3)*.10;
            p.save();
            p.translate(124*r*std::cos(a),44*r*std::sin(a));
            const double size = (i%4==0 ? 6 : 2)+3*std::sin(phase*3.14159);
            p.setBrush(i%2 ? QColor("#a5efff") : QColor("#ffe097"));
            p.drawPolygon(QPolygonF{{0,-size},{size*.45,0},{0,size},{-size*.45,0}});
            p.restore();
        }
        const double scale = 1-.65*std::exp(-6*phase)*std::cos(11*phase);
        p.scale(scale,scale);
        p.drawPixmap(QRect(-48,-48,96,96),emblem);
    }
};
}

void Game::showVictory(const QString &reward, const QStringList &titles)
{
    StageResult panel(this,true);
    auto *layout = new QVBoxLayout(&panel);
    layout->setContentsMargins(24,122,24,24);
    layout->setSpacing(10);
    auto label = [&](QString text, int size, QString color) {
        auto *line = new QLabel(text,&panel);
        line->setAlignment(Qt::AlignCenter);
        line->setStyleSheet(QString("color:%1;font:bold %2px 'Microsoft YaHei UI';").arg(color).arg(size));
        layout->addWidget(line);
    };
    label(stage_.id == 10 ? tr("十关全通！") : tr("第 %1 关挑战成功").arg(stage_.id),28,"#ffe5a3");
    label(tr("用了 %1 步     ·     得分 %2").arg(stage_.used).arg(score_),17,"#c1defa");
    layout->addSpacing(5);
    label(tr("下一关奖励"),14,"#8daed8");
    label(reward,23,"#79f6e4");
    if (!titles.isEmpty()) {
        label(tr("新称号"),14,"#8daed8");
        for (int i=0; i<titles.size(); i+=2)
            label(titles.mid(i,2).join("   ·   "),17,"#ffda88");
    }
    layout->addSpacing(8);
    auto *next = new QPushButton(stage_.id == 10 ? tr("重新挑战第一关") : tr("进入第 %1 关").arg(stage_.id+1),&panel);
    next->setDefault(true);
    next->setCursor(Qt::PointingHandCursor);
    next->setStyleSheet("QPushButton{background:#79e7ff;color:#10244a;font:bold 18px 'Microsoft YaHei UI';"
                        "padding:11px;border-radius:14px;} QPushButton:hover{background:#acfbff;}");
    connect(next,&QPushButton::clicked,&panel,&QDialog::accept);
    layout->addWidget(next);
    panel.exec();
}

void Game::finishStage()
{
    if (!stage_.won()) {
        StageResult panel(this,false);
        auto *layout = new QVBoxLayout(&panel);
        layout->setContentsMargins(20,120,20,22);
        layout->setSpacing(12);
        auto *heading = new QLabel(tr("第 %1 关 · 步数用完").arg(stage_.id),&panel);
        heading->setAlignment(Qt::AlignCenter);
        heading->setStyleSheet("color:#eafaff;font:bold 26px 'Microsoft YaHei UI';");
        layout->addWidget(heading);
        const int gems = qMax(0,stage_.target()-stage_.cleared);
        const int ice = int(stage_.ice.count());
        QStringList missing;
        if (gems) missing << tr("%1 颗宝石").arg(gems);
        if (ice) missing << tr("%1 块冰").arg(ice);
        auto *summary = new QLabel(tr("还差 %1").arg(missing.join("、")),&panel);
        summary->setAlignment(Qt::AlignCenter);
        summary->setStyleSheet("color:#ffdc99;font:bold 18px 'Microsoft YaHei UI';");
        layout->addWidget(summary);
        auto *progress = new MissionPanel(&panel);
        progress->setProgress(stage_.cleared,stage_.target(),ice,stage_.id+1);
        layout->addWidget(progress);
        auto *tip = new QLabel(ice ? tr("试试用星锤敲掉最后的冰层") : tr("试试用彩虹球一次清除同色宝石"),&panel);
        tip->setAlignment(Qt::AlignCenter);
        tip->setStyleSheet("color:#bfd7f2;font:15px 'Microsoft YaHei UI';");
        layout->addWidget(tip);
        auto *retry = new QPushButton(tr("再试一次"),&panel);
        retry->setDefault(true);
        retry->setCursor(Qt::PointingHandCursor);
        retry->setStyleSheet("QPushButton{background:#79e7ff;color:#10244a;font:bold 18px 'Microsoft YaHei UI';"
                             "padding:11px;border-radius:14px;} QPushButton:hover{background:#acfbff;}");
        connect(retry,&QPushButton::clicked,&panel,&QDialog::accept);
        layout->addWidget(retry);
        panel.exec();
    } else {
#ifdef JEWEL_GAMEPLAY_TEST
        QSettings save(QSettings::IniFormat,QSettings::UserScope,"JewelMatch","Journey");
#else
        QSettings save("JewelMatch","Journey");
#endif
        bonus_ = QRandomGenerator::global()->bounded(int(NoTool)+2);
        const QString reward = bonus_ < NoTool ? QString::fromUtf8(ToolNames[bonus_]) + " +1" :
            bonus_ == NoTool ? tr("步数 +3") : tr("撤销 +1");
        const int previous = save.value("medals",0).toInt();
        const int unlocked = stage_.medals() & ~previous;
        save.setValue("medals",previous | unlocked);
        QStringList names;
        for (int i=0;i<Titles.size();++i)
            if (unlocked & (1<<i)) names << Titles[i];

        const int next = stage_.id%10+1;
        save.setValue("next",next);
        save.setValue("reward",bonus_);
        showVictory(reward, names);
        stage_.id = next;
    }
    const auto previousBoard = isVisible() ? grab() : QPixmap();
    newGame();
    if (!previousBoard.isNull()) dissolve(this,previousBoard);
}
