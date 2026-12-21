#include "game.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScreen>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <cmath>

namespace {
const char *const GemNames[] = { "空格", "蓝菱形", "红六边形", "绿方形", "金星形", "紫三角形" };

// 每种宝石只绘制一次。外轮廓、切面和高光共用一套坐标，缩放时保持比例。
QPixmap makeGem(int id)
{
    const static QColor colors[]
        = { Qt::transparent, "#208cff", "#ff365c", "#0cd89a", "#ffad16", "#ad59ff" };
    const static QPolygonF outlines[] = { { }, { { 0, -49 }, { 46, 0 }, { 0, 49 }, { -46, 0 } },
        { { -22, -39 }, { 22, -39 }, { 45, 0 }, { 22, 39 }, { -22, 39 }, { -45, 0 } },
        { { -27, -37 }, { 27, -37 }, { 37, -27 }, { 37, 27 }, { 27, 37 }, { -27, 37 }, { -37, 27 },
            { -37, -27 } },
        { { 0, -48 }, { 14, -18 }, { 47, -13 }, { 23, 10 }, { 29, 43 }, { 0, 27 }, { -29, 43 }, { -23, 10 },
            { -47, -13 }, { -14, -18 } },
        { { -5, -43 }, { 5, -43 }, { 44, 25 }, { 39, 35 }, { -39, 35 }, { -44, 25 } } };
    QPixmap pix(144, 144);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(72, 70);
    p.scale(1.32, 1.32);
    const auto &shape = outlines[id];
    const QColor color = colors[id];
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 95));
    p.drawPolygon(shape.translated(0, 5));
    p.setBrush(color.darker(155));
    p.drawPolygon(shape);
    QPolygonF face;
    for (const auto &point : shape)
        face << point * (id == 4 ? .52 : .62) + QPointF(-2, -4);
    for (int i = 0; i < shape.size(); ++i) {
        const int j = (i + 1) % shape.size();
        const QPointF middle = (shape[i] + shape[j]) / 2;
        const int light = int(121 - middle.y() * 1.23 - middle.x() * .58) + (i % 2 ? -9 : 9);
        p.setBrush(color.lighter(light));
        p.drawPolygon(QPolygonF { shape[i], shape[j], face[j], face[i] });
    }
    QLinearGradient shine(-10, -27, 6, 29);
    shine.setColorAt(0, color.lighter(158));
    shine.setColorAt(.46, color.lighter(118));
    shine.setColorAt(1, color.darker(117));
    p.setBrush(shine);
    p.setPen(QPen(QColor(255, 255, 255, 100), 1.3));
    p.drawPolygon(face);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color.lighter(155), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolygon(shape);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 216));
    if (id == 5 || id == 4)
        p.translate(6, 4);
    p.drawPolygon(QPolygonF { { -13, -24 }, { -11, -17 }, { -4, -15 }, { -11, -13 }, { -13, -6 },
        { -15, -13 }, { -22, -15 }, { -15, -17 } });
    return pix;
}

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
    else if (name == "replay") {
        p.drawPolygon(QPolygonF { { 6, 4 }, { 20, 12 }, { 6, 20 } });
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
        if (!isEnabled())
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
    }
};

using Gems = QVector<int>;
enum class Phase { Start, Swap, Rebound, Clear, Fall, Shuffle };
struct Frame {
    Gems gems;
    qint64 score;
    Phase phase;
};

class Board final : public QWidget {
public:
    Board(int rows, int cols, QWidget *parent)
        : QWidget(parent)
        , rows(rows)
        , cols(cols)
    {
        for (int id = 1; id <= 5; ++id)
            art[id] = makeGem(id);
        setMinimumSize(22 * cols + 16, 22 * rows + 16);
        for (int i = 0; i < rows * cols; ++i)
            tiles.append(new Tile(this));
    }

    const int rows, cols;
    QVector<Tile *> tiles;
    QPixmap art[6];
    Gems current;
    QVector<Frame> frames;
    // 只保留最近一次成功交换的动画，试换失败不覆盖它。
    QVector<Frame> saved;
    int savedFirst = 0, savedSecond = 0;
    bool replaying = false;
    QVector<int> preview;
    int first = 0, second = 0;
    int step = 0;
    qreal progress = 0;
    bool recording = false;

    void resizeEvent(QResizeEvent *) override
    {
        const int size = qMin((width() - 16) / cols, (height() - 16) / rows);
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
        p.setPen(QPen(QColor("#364969"), 1.3));
        p.setBrush(QColor("#0b1226"));
        p.drawRoundedRect(bounds.adjusted(-7, -7, 7, 7), 16, 16);
        p.setPen(Qt::NoPen);
        const int side = tiles.first()->width();
        for (int i = 0; i < tiles.size(); ++i) {
            p.setBrush((i / cols + i % cols) % 2 ? QColor("#1c2944") : QColor("#202f4e"));
            p.drawRoundedRect(
                QRectF(tiles[i]->geometry()).adjusted(1.5, 1.5, -1.5, -1.5), side * .14, side * .14);
        }
        p.setClipRect(bounds);
        auto center = [&](int i) { return QRectF(tiles[i]->geometry()).center(); };
        auto draw = [&](int gem, QPointF pos, qreal scale = 1.) {
            if (gem <= 0 || gem > 5 || scale <= 0)
                return;
            const qreal half = side * .414 * scale;
            p.drawPixmap(
                QRectF(pos.x() - half, pos.y() - half, 2 * half, 2 * half), art[gem], art[gem].rect());
        };
        if (step == 0) {
            for (int i = 0; i < current.size(); ++i)
                draw(current[i], center(i));
            // 淡青底色标记预测会消除的格子，金色虚线保留给交换点。
            p.setPen(QPen(QColor("#69f2db"), 2));
            p.setBrush(QColor(78, 241, 218, 48));
            for (int i : preview)
                p.drawRoundedRect(QRectF(tiles[i]->geometry()).adjusted(4,4,-4,-4), 7, 7);
            return;
        }
        const auto &from = frames[step - 1].gems;
        const auto &to = frames[step].gems;
        const auto phase = frames[step].phase;
        const qreal t = progress;
        if (phase == Phase::Fall) {
            // 从列底逆推来源。越过顶端的负行号代表从盘外落入的新宝石。
            for (int col = 0; col < cols; ++col) {
                int src = rows - 1;
                for (int row = rows - 1; row >= 0; --row) {
                    while (src >= 0 && !from[src * cols + col])
                        --src;
                    const int i = row * cols + col;
                    draw(to[i], center(i) + QPointF(0, (src - row) * side * (1 - t * t)));
                    --src;
                }
            }
            return;
        }
        for (int i = 0; i < from.size(); ++i) {
            const auto pos = center(i);
            if (phase == Phase::Clear && !to[i]) {
                p.setBrush(QColor(255, 225, 142, int(145 * (1 - t))));
                const qreal radius = side * (.23 + .25 * t);
                p.drawEllipse(pos, radius, radius);
                draw(from[i], pos, 1 - t * t);
            }
            else if (phase == Phase::Shuffle) {
                draw(t < .5 ? from[i] : to[i], pos, std::abs(2 * t - 1));
            }
            else if ((phase == Phase::Swap || phase == Phase::Rebound) && (i == first || i == second)) {
                const QPointF delta = center(i == first ? second : first) - pos;
                const qreal ease = t * t * (3 - 2 * t);
                draw(from[i], pos + delta * ease + QPointF(-delta.y(), delta.x()) * (1.2 * t * (1 - t)));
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
                if (!to[i]) {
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
                : QString("COMBO ×%1   +%2").arg(round).arg(delta);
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
        }
    }
};

// 布局与窗口同寿命，提示标记和播放进度均属于视图，不写入撤销快照。
class GameView final : public QVBoxLayout {
public:
    Board *board;
    QLabel *status;
    QPushButton *hint;
    QPushButton *restart;
    QPushButton *replay;
    QComboBox *speed;
    QVariantAnimation *timeline;

    GameView(QWidget *parent, int rows, int cols, QLabel *score, QPushButton *undo)
        : QVBoxLayout(parent)
        , board(new Board(rows, cols, parent))
        , status(new QLabel(parent))
        , hint(new QPushButton("提示", parent))
        , restart(new QPushButton("重新开始", parent))
        , replay(new QPushButton("回放", parent))
        , speed(new QComboBox(parent))
        , timeline(new QVariantAnimation(parent))
    {
        setContentsMargins(20, 16, 20, 20);
        setSpacing(10);
        parent->setWindowIcon(QIcon(board->art[1]));
        parent->setObjectName("jewelMatch");
        parent->setStyleSheet(R"(
            QWidget#jewelMatch { background: qlineargradient(x1:0,y1:0,x2:1,y2:1,
                stop:0 #1b2a49,stop:0.56 #131e36,stop:1 #12182e); }
            QLabel { color: #f4f8ff; font: 14px "Microsoft YaHei UI"; }
            QLabel#title { font-size: 24px; font-weight: 700; }
            QLabel#caption { color: #6be5dc; font: bold 11px "Segoe UI"; letter-spacing: 3px; }
            QLabel#score { color: #ffdc79; font: bold 28px "Segoe UI"; }
            QLabel#scoreTitle { color: #b2c2dd; font-size: 12px; }
            QComboBox { color: #79eddd; background: #203354; border: 1px solid #415574;
                padding: 4px 6px; border-radius: 7px; font: bold 13px "Segoe UI"; }
            QComboBox QAbstractItemView { background: #203354; color: white; selection-background-color: #415574; }
            QLabel#status { color: #d1def5; font-size: 14px; }
            QPushButton[command="true"] { background: #263855; color: #e3edff;
                border: 1px solid #415574; border-radius: 11px; min-height: 42px;
                font: bold 15px "Microsoft YaHei UI"; }
            QPushButton[command="true"]:hover { background: #354d73; }
            QPushButton[command="true"]:pressed { background: #172842; }
            QPushButton#hint { color: #102340; background: #67e5d6; border-color: #81f4e9; }
            QPushButton#hint:hover { background: #99f5e9; }
            QPushButton#hint:pressed { background: #4acaba; }
            QPushButton[command="true"]:focus { border: 2px solid #ffffff; }
            QPushButton[command="true"]:disabled, QPushButton#hint:disabled {
                color: #8797b4; background: #1c2840; border-color: #32405a; }
        )");
        auto *head = new QHBoxLayout;
        head->setContentsMargins(4, 0, 6, 0);
        auto *logo = new QLabel(parent);
        auto badge = board->art[1].scaled(92, 92, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        badge.setDevicePixelRatio(2);
        logo->setPixmap(badge);
        head->addWidget(logo);
        auto *brand = new QVBoxLayout;
        brand->setSpacing(0);
        auto *title = new QLabel("宝石消消乐", parent);
        auto *caption = new QLabel("JEWEL MATCH", parent);
        title->setObjectName("title");
        caption->setObjectName("caption");
        brand->addWidget(title);
        brand->addWidget(caption);
        head->addLayout(brand);
        head->addStretch();
        auto *points = new QVBoxLayout;
        points->setSpacing(0);
        auto *label = new QLabel("当前得分", parent);
        label->setObjectName("scoreTitle");
        score->setObjectName("score");
        score->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        score->setMinimumWidth(100);
        points->addWidget(label, 0, Qt::AlignRight);
        points->addWidget(score);
        head->addLayout(points);
        addLayout(head);
        addWidget(board, 1);
        status->setObjectName("status");
        status->setAlignment(Qt::AlignCenter);
        status->setMinimumHeight(24);
        status->setWordWrap(true);
        auto *info = new QHBoxLayout;
        speed->setObjectName("speed");
        speed->setToolTip("回放速度");
        speed->setAccessibleName("回放速度");
        for (double rate : {0.5, 1.0, 2.0})
            speed->addItem(QString("%1×").arg(rate), rate);
        speed->setCurrentIndex(1);
        info->addWidget(status, 1);
        info->addWidget(speed);
        addLayout(info);
        auto *commands = new QHBoxLayout;
        hint->setObjectName("hint");
        undo->setObjectName("undo");
        restart->setObjectName("restart");
        hint->setToolTip("金框标出交换位置，青色标出首轮消除范围");
        replay->setObjectName("replay");
        replay->setToolTip("回放最近一次有效交换，不改变得分");
        for (auto *btn : { hint, undo, replay, restart }) {
            btn->setProperty("command", true);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setIcon(actionIcon(btn->objectName()));
            btn->setIconSize(QSize(20, 20));
            commands->addWidget(btn, 1);
        }
        addLayout(commands);
        const int side = qBound(24, (parent->screen()->availableGeometry().height() - 245) / rows, 60);
        parent->setMinimumWidth(362);
        parent->resize(cols * side + 56, rows * side + 198);
    }

    void showHint(int a, int b)
    {
        for (int i : { a, b }) {
            board->tiles[i]->setProperty("hinted", true);
            board->tiles[i]->update();
        }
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
    undoButton_ = new QPushButton(this);
    auto *ui = new GameView(this, rows_, cols_, scoreLabel_, undoButton_);
    auto *board = ui->board;
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            auto *tile = board->tiles[r * cols_ + c];
            buttons_[r][c] = tile;
            connect(tile, &QPushButton::clicked, this, [this, r, c] { onCellClicked({ r, c }); });
        }
    }
    connect(ui->restart, &QPushButton::clicked, this, &Game::newGame);
    connect(undoButton_, &QPushButton::clicked, this, &Game::undo);
    connect(ui->hint, &QPushButton::clicked, this, [this, ui] {
        if (state_ != State::Ready)
            return;
        selected_ = { -1, -1 };
        refreshBoard();
        // 每对邻格只试一次。先恢复盘面，再按首轮去重数量比较，同分保留先发现者。
        int moves = 0, first = -1, second = -1;
        auto check = [&](int r, int c, int y, int x) {
            int &a = board_[r][c], &b = board_[y][x];
            if (!a || !b || a == b) return;
            bool marked[MaxSize][MaxSize]{};
            qSwap(a, b);
            const bool found = findMatches(marked);
            qSwap(a, b);
            if (!found || (!marked[r][c] && !marked[y][x])) return;
            ++moves;
            QVector<int> hits;
            for (int i = 0; i < rows_; ++i)
                for (int j = 0; j < cols_; ++j)
                    if (marked[i][j]) hits.append(i * cols_ + j);
            if (hits.size() > ui->board->preview.size()) {
                ui->board->preview = hits;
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
        ui->showHint(first, second);
        ui->status->setText(tr("%1 种走法 · 金框交换 · 首轮 +%2")
            .arg(moves).arg(ui->board->preview.size() * PointsPerGem));
        ui->board->update();
    });
    // 只读取帧，不进入交换、补充或快照逻辑。
    connect(ui->replay, &QPushButton::clicked, this, [this, ui, board] {
        if (state_ != State::Ready || board->saved.isEmpty()) return;
        selected_ = {-1, -1};
        refreshBoard();
        board->frames = board->saved;
        board->first = board->savedFirst;
        board->second = board->savedSecond;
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
                    ? tr("回放 · %1 颗 × %2 × %3 = %4 分")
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
        board->step = 0;
        const bool replay = board->replaying;
        board->replaying = false;
        board->frames.clear();
        state_ = State::Ready;
        refreshBoard();
        board->tiles[board->second]->setFocus(Qt::OtherFocusReason);
        QString message = tr("本回合 +%1 分").arg(gain);
        if (rounds > 1)
            message = tr("%1 连消   +%2 分").arg(rounds).arg(gain);
        if (shuffled)
            message += tr("，已自动洗牌");
        if (replay) message.prepend(tr("回放结束 · "));
        ui->status->setText(gain ? message : tr("未能消除，已换回原位"));
    });
    newGame();
}

void Game::onCellClicked(Cell cell)
{
    if (state_ != State::Ready)
        return;
    const int distance = qAbs(selected_.row - cell.row) + qAbs(selected_.col - cell.col);
    if (selected_.row < 0 || distance != 1) {
        selected_ = distance == 0 ? Cell { -1, -1 } : cell;
        refreshBoard();
        return;
    }

    const Cell first = selected_;
    selected_ = { -1, -1 };
    // 隐藏窗口无需动画，保持原有的同步调用约定。
    if (!isVisible()) {
        trySwap(first, cell);
        refreshBoard();
        return;
    }
    auto *ui = static_cast<GameView *>(layout());
    auto *board = ui->board;
    refreshBoard();
    board->first = first.row * cols_ + first.col;
    board->second = cell.row * cols_ + cell.col;
    auto swapped = board->current;
    swapped.swapItemsAt(board->first, board->second);
    board->frames = { { board->current, score_, Phase::Start }, { swapped, score_, Phase::Swap } };
    board->recording = true;
    trySwap(first, cell);
    board->recording = false;

    if (score_ == board->frames.first().score) {
        // 无效交换或整个回合回滚，丢弃中间盘面。
        board->frames.resize(2);
        board->frames.append({ board->current, score_, Phase::Rebound });
    }
    else {
        const auto finalGems = copyGems(board_, rows_, cols_);
        if (board->frames.last().gems != finalGems)
            board->frames.append({ finalGems, score_, Phase::Shuffle });
        board->saved = board->frames;
        board->savedFirst = board->first;
        board->savedSecond = board->second;
    }
    playFrames(false);
}

// 正常动画与回放共用同一条时间轴。倍速只用于回放。
void Game::playFrames(bool replay)
{
    auto *ui = static_cast<GameView *>(layout());
    auto *board = ui->board;
    board->replaying = replay;
    state_ = State::Swapping;
    ui->replay->setEnabled(false);
    ui->speed->setEnabled(false);
    board->setEnabled(false);
    ui->hint->setEnabled(false);
    ui->restart->setEnabled(false);
    undoButton_->setEnabled(false);
    ui->status->setText(replay ? tr("正在回放") : tr("正在交换"));
    const int stages = board->frames.size() - 1;
    const double rate = replay ? ui->speed->currentData().toDouble() : 1.;
    ui->timeline->setDuration(int(qMin(300 * stages, 5000) / rate));
    ui->timeline->setStartValue(0.);
    ui->timeline->setEndValue(double(stages));
    ui->timeline->start();
}

void Game::refreshBoard()
{
    auto *ui = static_cast<GameView *>(layout());
    auto *board = ui->board;
    if (board->recording) {
        if (state_ == State::Resolving) {
            const auto phase = board->frames.last().phase == Phase::Clear ? Phase::Fall : Phase::Clear;
            board->frames.append({ copyGems(board_, rows_, cols_), score_, phase });
        }
        return;
    }
    if (ui->timeline->state() == QAbstractAnimation::Running)
        return;
    const bool ready = state_ == State::Ready;
    board->preview.clear();
    // 有效交换一定增加得分，撤销和重开会使旧回放失效。
    if (undoStack_.empty() || (!board->saved.isEmpty() && board->saved.last().score != score_))
        board->saved.clear();
    ui->replay->setEnabled(ready && !board->saved.isEmpty());
    ui->speed->setEnabled(ready);
    board->current = copyGems(board_, rows_, cols_);
    board->setEnabled(ready);
    ui->hint->setEnabled(ready);
    ui->restart->setEnabled(ready || state_ == State::GameOver);
    scoreLabel_->setText(QString::number(score_));
    undoButton_->setText(tr("撤销 (%1)").arg(undoStack_.size()));
    undoButton_->setEnabled(ready && !undoStack_.empty());
    ui->status->setText(selected_.row < 0 ? tr("交换相邻宝石，横向或纵向连成 3 颗即可消除")
                                          : tr("点击相邻宝石交换，再点一次取消选中"));
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c) {
            auto *tile = buttons_[r][c];
            tile->setProperty("hinted", false);
            tile->setChecked(r == selected_.row && c == selected_.col);
            const int gem = board_[r][c];
            const auto name = gem >= 0 && gem <= 5 ? QString::fromUtf8(GemNames[gem]) : tr("未知宝石");
            tile->setAccessibleName(tr("第 %1 行第 %2 列，%3").arg(r + 1).arg(c + 1).arg(name));
        }
    board->update();
}
