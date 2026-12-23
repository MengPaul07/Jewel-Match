#include "spaceart.h"
#include "game.h"
#include <QPainterPath>
#include <QRandomGenerator>
#include <cmath>

namespace SpaceArt {
namespace {
const QColor hues[] = { Qt::transparent, "#167bff", "#ff204e", "#03db9c", "#ffab09", "#a94bff", "#ffcb55" };

QPolygonF panel(QRectF r, qreal cut)
{
    const auto a = r.topLeft(), b = r.bottomRight();
    return { a + QPointF(cut, 0), { b.x() - cut, a.y() }, { b.x(), a.y() + cut },
        b - QPointF(0, cut), b - QPointF(cut, 0), { a.x() + cut, b.y() },
        { a.x(), b.y() - cut }, a + QPointF(0, cut) };
}

void halo(QPainter &p, QPointF center, qreal radius, QColor tint)
{
    QRadialGradient light(center, radius);
    light.setColorAt(0, tint);
    tint.setAlpha(0);
    light.setColorAt(1, tint);
    p.setPen(Qt::NoPen);
    p.setBrush(light);
    p.drawEllipse(center, radius, radius);
}

void glint(QPainter &p, QPointF at, qreal size)
{
    p.save();
    p.translate(at);
    p.scale(size, size);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(245, 255, 255, 240));
    p.drawPolygon(QPolygonF { { 0,-1 }, { .14,-.16 }, { .85,0 }, { .14,.16 },
                               { 0,1 }, { -.14,.16 }, { -.85,0 }, { -.14,-.16 } });
    p.restore();
}

// 星图只在窗口尺寸或屏幕缩放变化时重绘，使用独立随机数以免影响补珠。
void drawSky(QPainter &p, int w, int h)
{
    p.fillRect(0, 0, w, h, QColor("#05091b"));
    halo(p, { w * .13, 70 }, w * .78, QColor(13, 74, 154, 115));
    halo(p, { w * .89, h * .79 }, w * .84, QColor(82, 36, 160, 100));
    halo(p, { w * .75, 5 }, 192, QColor(69, 46, 179, 115));
    QRandomGenerator stars(428);
    for (int i = 0; i < w * h / 470; ++i) {
        const QPointF at(stars.bounded(w), stars.bounded(h));
        const qreal size = .25 + stars.generateDouble() * .65;
        p.setBrush(QColor(179, 212, 255, stars.bounded(55, 210)));
        p.drawEllipse(at, size, size);
        if (i % 31 == 0) {
            halo(p, at, 6, QColor(93, 173, 255, 112));
            glint(p, at, 2.3);
        }
    }

    // 倾斜的行星环分两半画，中间由行星遮挡。
    p.save();
    p.translate(qMax(w * .59, 245.), 80);
    const qreal scale = qBound(.58, (w - 230) / 305., 1.);
    p.scale(scale, scale);
    p.rotate(-14);
    halo(p, { -19, -31 }, 112, QColor(67, 118, 255, 180));
    auto rings = [&](int half) {
        for (int i = 0; i < 5; ++i) {
            const int radius = 91 + i * 7;
            p.setPen(QPen(QColor(151, 186, 255, i == 1 ? 155 : 80), i == 1 ? 2.5 : .8));
            p.drawArc(QRectF(-radius, -radius * .17, 2 * radius, radius * .34), half * 180 * 16, 180 * 16);
        }
    };
    rings(0);
    QRadialGradient planet(12, 19, 86);
    planet.setColorAt(0, "#070a22");
    planet.setColorAt(.62, "#101844");
    planet.setColorAt(.82, "#233682");
    planet.setColorAt(.95, "#486cdb");
    planet.setColorAt(1, "#77deff");
    p.setBrush(planet);
    p.setPen(QPen(QColor(156, 222, 255, 168), 1.1));
    p.drawEllipse(QPointF(), 61, 61);
    rings(1);
    halo(p, { -19, -58 }, 27, QColor(56, 202, 255, 168));
    glint(p, { -19, -58 }, 4);
    p.restore();
}
} // namespace

void Sky::paintEvent(QPaintEvent *)
{
    const qreal ratio = devicePixelRatioF();
    if (backdrop.size() != size() * ratio || backdrop.devicePixelRatio() != ratio) {
        backdrop = QPixmap(size() * ratio);
        backdrop.setDevicePixelRatio(ratio);
        QPainter brush(&backdrop);
        brush.setRenderHint(QPainter::Antialiasing);
        drawSky(brush, width(), height());
    }
    QPainter(this).drawPixmap(0, 0, backdrop);
}

QPixmap emblem()
{
    QPixmap badge(120, 120);
    badge.fill(Qt::transparent);
    badge.setDevicePixelRatio(2);
    QPainter p(&badge);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(30, 30);
    halo(p, {}, 30, QColor(28, 192, 255, 136));
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#6bf6ff"), 1.5));
    p.drawPolyline(QPolygonF { {-23,0}, {-23,-10}, {0,-25}, {23,-10}, {23,0} });
    p.setPen(QPen(QColor("#797aff"), 2));
    p.drawPolyline(QPolygonF { {-23,5}, {-23,11}, {0,26}, {23,11}, {23,5} });
    p.setPen(Qt::NoPen);
    const QPointF a(-17,-4), b(0,-15), c(17,-4), d(0,18), e(0,2);
    p.setBrush(QColor("#abffff"));
    p.drawPolygon(QPolygonF { a,b,c,e });
    p.setBrush(QColor("#10d9ff"));
    p.drawPolygon(QPolygonF { a,e,d });
    p.setBrush(QColor("#4973ff"));
    p.drawPolygon(QPolygonF { c,e,d });
    glint(p, a, 6);
    return badge;
}

QPixmap gem(int id)
{
    const static QPolygonF outlines[] = { { }, { { 0, -49 }, { 46, 0 }, { 0, 49 }, { -46, 0 } },
        { { -22, -39 }, { 22, -39 }, { 45, 0 }, { 22, 39 }, { -22, 39 }, { -45, 0 } },
        { { -27, -37 }, { 27, -37 }, { 37, -27 }, { 37, 27 }, { 27, 37 }, { -27, 37 }, { -37, 27 },
            { -37, -27 } },
        { { 0, -48 }, { 14, -18 }, { 47, -13 }, { 23, 10 }, { 29, 43 }, { 0, 27 }, { -29, 43 }, { -23, 10 },
            { -47, -13 }, { -14, -18 } },
        { { -5, -43 }, { 5, -43 }, { 44, 25 }, { 39, 35 }, { -39, 35 }, { -44, 25 } } };
    QPixmap pix(192, 192);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(96, 94);
    p.scale(1.52, 1.52);
    if (id == Game::Orb) {
        halo(p, {}, 63, QColor(255, 210, 100, 185));
        QConicalGradient spectrum(0, 0, 15);
        for (int n = 0; n <= 12; ++n)
            spectrum.setColorAt(n / 12., QColor::fromHsv(n * 30 % 360, 210, 250));
        p.setPen(QPen(QColor("#fff2b3"), 2.6));
        p.setBrush(spectrum);
        p.drawEllipse(QPointF(), 44, 44);
        QRadialGradient glass(-12, -18, 65);
        glass.setColorAt(0, QColor(255,255,255,192));
        glass.setColorAt(.52, Qt::transparent);
        glass.setColorAt(.9, QColor(29,12,98,135));
        glass.setColorAt(1, QColor(255,255,255,115));
        p.setPen(Qt::NoPen);
        p.setBrush(glass);
        p.drawEllipse(QPointF(), 42, 42);
        p.setBrush(Qt::white);
        p.drawPolygon(QPolygonF { {0,-30}, {8,-8}, {27,0}, {8,8}, {0,30}, {-8,8}, {-27,0}, {-8,-8} });
        glint(p, {-23,-24}, 9);
        glint(p, {23,22}, 6);
        return pix;
    }
    const auto &shape = outlines[id];
    const auto &color = hues[id];
    QColor glow = color;
    glow.setAlpha(142);
    halo(p, {0, 3}, 63, glow);
    p.setBrush(color.darker(245));
    p.drawPolygon(shape.translated(0, 4));
    QPolygonF face;
    for (const auto &point : shape)
        face << point * (id == 4 ? .56 : .60) + QPointF(-1, -3);

    // 每条棱分成一明一暗两块三角切面，顶部朝向光源。
    for (int i = 0; i < shape.size(); ++i) {
        const int j = (i + 1) % shape.size();
        const QPointF mid = (shape[i] + shape[j]) * .5;
        const int light = int(111 - mid.y() * 1.28 - mid.x() * .52);
        p.setBrush(color.lighter(light + 25));
        p.drawPolygon(QPolygonF { shape[i], shape[j], face[i] });
        p.setBrush(color.lighter(light - 11));
        p.drawPolygon(QPolygonF { shape[j], face[j], face[i] });
    }
    QLinearGradient lens(-9, -24, 4, 26);
    lens.setColorAt(0, color.lighter(167));
    lens.setColorAt(.42, color.lighter(114));
    lens.setColorAt(.55, color);
    lens.setColorAt(1, color.darker(140));
    p.setBrush(lens);
    p.setPen(QPen(QColor(255, 255, 255, 117), 1.2));
    p.drawPolygon(face);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 49));
    p.drawPolygon(QPolygonF { face.first(), face[1], QPointF(4, 0), face.last() });
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color.lighter(164), 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolygon(shape);
    glint(p, id >= 4 ? QPointF(-7, -10) : QPointF(-13, -15), 8);
    return pix;
}

void drawGrid(QPainter &p, const QRectF &bounds, int rows, int cols)
{
    const QRectF edge = bounds.adjusted(-9, -9, 9, 9);
    QLinearGradient rim(edge.topLeft(), edge.bottomRight());
    rim.setColorAt(0, "#53eaff");
    rim.setColorAt(.38, "#276198");
    rim.setColorAt(.65, "#424985");
    rim.setColorAt(1, "#b486ff");
    p.setBrush(QColor("#080f25"));
    p.setPen(QPen(rim, 1.3));
    p.drawPolygon(panel(edge, 16));
    p.setPen(QPen(QColor("#273c67"), 1));
    p.drawPolygon(panel(bounds.adjusted(-4,-4,4,4), 10));

    for (int x : { -1, 1 }) {
        for (int y : { -1, 1 }) {
            p.save();
            p.translate(x == 1 ? edge.left() : edge.right(), y == 1 ? edge.top() : edge.bottom());
            p.scale(x, y);
            const QColor accent = x == 1 ? "#64f4ff" : "#a891ff";
            p.setPen(QPen(accent, 2.6));
            p.drawPolyline(QPolygonF { {0,33}, {0,16}, {16,0}, {42,0} });
            for (int i : {48, 54, 60})
                p.drawLine(i, 2, i + 2, -2);
            p.restore();
        }
    }
    const qreal side = bounds.width() / cols;
    p.setPen(QPen(QColor(88, 145, 220, 44), .9));
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            p.setBrush((r+c)%2 ? QColor("#101e39") : QColor("#152342"));
            const QRectF cell(bounds.left() + c * side, bounds.top() + r * side, side, side);
            p.drawRoundedRect(cell.adjusted(1.4,1.4,-1.4,-1.4), side * .11, side * .11);
        }
    p.setPen(Qt::NoPen);
}

void burst(QPainter &p, QPointF center, int side, int id, qreal t)
{
    if (id < 1 || id > Game::Orb)
        return;
    p.save();
    p.translate(center);
    p.setOpacity(1 - t * t);
    const QColor color = hues[id].lighter(155);
    halo(p, {}, side * .65, color);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color, side * .032));
    const qreal radius = side * (.18 + .38 * t);
    p.drawEllipse(QPointF(), radius, radius);
    p.setPen(Qt::NoPen);
    p.rotate(25 * t);
    for (int i = 0; i < 8; ++i) {
        p.rotate(45);
        glint(p, {0, -radius * (i % 2 ? 1.19 : .83)}, side * .09);
    }
    p.restore();
}

void Command::paintEvent(QPaintEvent *)
{
    const bool primary = objectName() == "hint";
    const bool hover = isEnabled() && underMouse() && !isDown();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const auto box = QRectF(rect()).adjusted(1, 1, -1, -1);
    QLinearGradient fill(box.topLeft(), box.bottomRight());
    fill.setColorAt(0, primary ? "#83ffff" : "#19345a");
    fill.setColorAt(1, primary ? "#40bcff" : "#161c3c");
    const auto shape = panel(box, 8);
    const QColor border = hasFocus() || hover ? "#ffffff" : primary ? "#93ffff" : "#476495";
    p.setPen(QPen(isEnabled() ? border : QColor("#364567"), hasFocus() ? 2 : 1.1));
    p.setBrush(isEnabled() ? QBrush(fill) : QBrush(QColor("#101b33")));
    p.drawPolygon(shape);
    if (isDown() || hover) {
        p.setPen(Qt::NoPen);
        p.setBrush(isDown() ? QColor(0, 10, 40, 58) : QColor(203, 246, 255, 47));
        p.drawPolygon(shape);
    }
    const int gap = 6, iconSide = width() < 120 ? 17 : 20;
    const int left = (width() - iconSide - gap - fontMetrics().horizontalAdvance(text())) / 2;
    p.translate(0, isDown() ? 1 : 0);
    if (!isEnabled())
        p.setOpacity(.62);
    icon().paint(&p, QRect(left, (height() - iconSide) / 2, iconSide, iconSide),
        Qt::AlignCenter, !isEnabled() && primary ? QIcon::Disabled : QIcon::Normal);
    p.setPen(primary && isEnabled() ? QColor("#051a39") : QColor("#e1edff"));
    p.drawText(rect().adjusted(left + iconSide + gap, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, text());
}
} // namespace SpaceArt

#include <QPainterPath>
#include <cmath>

void SpaceArt::praise(QPainter &p, QRectF bounds, QPointF score, int round, int count, double t)
{
    const bool amazing = round >= 3 || count >= 9;
    const QString word = amazing ? "AMAZING!" : round == 2 ? "COMBO!" : "BRILLIANT!";
    const QColor bright(amazing ? "#ffef89" : round == 2 ? "#8bffff" : "#ffc4ff");
    const QColor base(amazing ? "#ff633e" : round == 2 ? "#3284ff" : "#ac4eff");
    QFont font("Segoe UI Black");
    font.setWeight(QFont::Black);
    font.setPixelSize(72);
    QFontMetricsF metrics(font);
    const double width = metrics.horizontalAdvance(word);
    const double unit = qMin(bounds.width()*.70/width, bounds.height()/385.);
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setOpacity(qBound(0.,qMin(t*10,(1-t)*5),1.));
    p.translate(bounds.center().x(),bounds.center().y() +
        (score.y() > bounds.center().y() ? -.23 : .23)*bounds.height() - 10*t);
    p.scale(unit,unit);
    p.rotate(-5);
    QPainterPath letters;
    // 每个字母沿浅弧依次弹起，短暂回弹后停在同一条弧线上。
    double x = -width/2;
    for (int i=0; i<word.size(); ++i) {
        const double advance = metrics.horizontalAdvance(word[i]);
        const double u = qBound(0.,(t-.014*i)*3.5,1.);
        const double spring = 1 - std::pow(1-u,3)*std::cos(6*u);
        const double offset = (x+advance/2)/width;
        QTransform m;
        m.translate(x+advance/2,20+54*offset*offset+22*(1-spring));
        m.rotate(16*offset);
        m.shear(-.17,0);
        m.scale(spring,spring);
        QPainterPath letter;
        letter.addText(-advance/2,0,font,QString(word[i]));
        letters.addPath(m.map(letter));
        x += advance;
    }
    const QRectF box = letters.boundingRect();
    auto outline = [&](QColor color, double size) {
        p.strokePath(letters,QPen(color,size,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    };
    p.save();
    p.translate(0,6);
    outline(QColor("#140e39"),15);
    p.fillPath(letters,base.darker(175));
    p.restore();
    outline(QColor("#251751"),13);
    outline(bright,6);
    outline(QColor("#312058"),3);
    QLinearGradient enamel(box.topLeft(),box.bottomLeft());
    enamel.setColorAt(0,Qt::white);
    enamel.setColorAt(.42,bright);
    enamel.setColorAt(.49,base.lighter(125));
    enamel.setColorAt(1,base);
    p.fillPath(letters,enamel);
    // 斜向高光限制在字形内部。
    const double shine = width*(t*1.9-1.05);
    QLinearGradient glint(shine-40,-10,shine+40,14);
    glint.setColorAt(0,Qt::transparent);
    glint.setColorAt(.5,QColor(255,255,255,220));
    glint.setColorAt(1,Qt::transparent);
    p.fillPath(letters,glint);
    p.setPen(Qt::NoPen);
    for (int i=0;i<12;++i) {
        const double a=i*3.14159265/6;
        const double r=1-.54*std::pow(1-t,4)+.12*t;
        const double size=(i%3 ? 7 : 14)*std::sin(t*3.14159265);
        p.save();
        p.translate((width*.5+32)*r*std::cos(a),68*r*std::sin(a));
        p.rotate(50*t);
        p.setBrush(i%2 ? bright : QColor(Qt::white));
        p.drawPolygon(QPolygonF{{0,-size},{size*.2,-size*.2},{size*.7,0},{size*.2,size*.2},
            {0,size},{-size*.2,size*.2},{-size*.7,0},{-size*.2,-size*.2}});
        p.restore();
    }
    p.restore();
}
