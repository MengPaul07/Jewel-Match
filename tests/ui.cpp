#include "game.h"
#include <QApplication>
#include <QComboBox>
#include <QEventLoop>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QTimer>
#include <QVariantAnimation>
#include <cstdio>
#include <cstdlib>

#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "line %d: %s\n", __LINE__, #x);                                           \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)

// 使用真实按钮与事件循环。与隐藏窗口的回合测试分开，以覆盖动画回放期间的输入锁。
struct TurnTest {
    // 模拟 Qt 按下后持续向起点按钮派送事件，即便指针已离开该按钮。
    static void mouse(QPushButton *tile, QEvent::Type type, QPoint offset = {})
    {
        const QPoint local = tile->rect().center() + offset;
        QMouseEvent event(type, local, tile->mapToGlobal(local),
            type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
            type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(tile, &event);
    }

    static void drag(QPushButton *tile, QPoint offset)
    {
        mouse(tile, QEvent::MouseButtonPress);
        mouse(tile, QEvent::MouseMove, offset);
        mouse(tile, QEvent::MouseButtonRelease, offset);
    }

    static void checkPosition(const Game &g, const Game::Snapshot &expected, int depth)
    {
        CHECK(g.score_ == expected.score && g.undoStack_.size() == depth);
        for (int r = 0; r < g.rows_; ++r)
            for (int c = 0; c < g.cols_; ++c)
                CHECK(g.board_[r][c] == expected.board[r][c]);
    }

    static void run()
    {
        auto playFor = [](int ms) {
            QEventLoop loop;
            QTimer::singleShot(ms, &loop, &QEventLoop::quit);
            loop.exec();
        };
        Game g;
        auto *hint = g.findChild<QPushButton *>("hint");
        auto *restart = g.findChild<QPushButton *>("restart");
        auto *animation = g.findChild<QVariantAnimation *>();
        CHECK(hint && restart && animation);
        auto &cells = g.buttons_;
        auto hinted = [&] {
            int count = 0;
            for (int r = 0; r < g.rows_; ++r)
                for (int c = 0; c < g.cols_; ++c)
                    count += cells[r][c]->property("hinted").toBool();
            return count;
        };
        auto finish = [&] {
            QEventLoop loop;
            QObject::connect(animation, &QVariantAnimation::finished, &loop, &QEventLoop::quit);
            QTimer::singleShot(6500, &loop, &QEventLoop::quit);
            loop.exec();
            CHECK(g.state_ == Game::State::Ready && hint->isEnabled() && restart->isEnabled());
            CHECK(cells[0][0]->isEnabled() && g.scoreLabel_->text().toLongLong() == g.score_);
        };
        auto *status = g.findChild<QLabel *>("status");
        CHECK(status);
        auto capture = [&](const QString &name) {
            if (status->width() < status->fontMetrics().horizontalAdvance(status->text()))
                qWarning() << name << status->text() << status->width() << status->fontMetrics().horizontalAdvance(status->text());
            CHECK(status->width() >= status->fontMetrics().horizontalAdvance(status->text()));
            if (qEnvironmentVariableIsSet("JEWEL_CAPTURE"))
                CHECK(g.grab().save(qEnvironmentVariable("JEWEL_CAPTURE") + "/" + name + ".png"));
        };

        g.setAttribute(Qt::WA_DontShowOnScreen);
        g.show();
        QApplication::processEvents();
        auto *assistant = g.findChild<QWidget *>("announcer");
        CHECK(assistant && assistant->isVisible() && assistant->isAncestorOf(status));
        CHECK(assistant->findChild<QPushButton *>("replay"));
        CHECK(!g.undoButton_->isEnabled());
        cells[0][0]->setFocus();
        QKeyEvent right(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
        QApplication::sendEvent(cells[0][0], &right);
        CHECK(g.focusWidget() == cells[0][1]);
        QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
        QApplication::sendEvent(cells[0][1], &enter);
        CHECK(cells[0][1]->isChecked());
        cells[0][1]->click();
        cells[0][0]->click();
        CHECK(cells[0][0]->isChecked());
        cells[0][0]->click();
        CHECK(!cells[0][0]->isChecked());
        cells[0][0]->click();
        cells[1][1]->click();
        CHECK(!cells[0][0]->isChecked() && cells[1][1]->isChecked());
        cells[1][1]->click();

        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                g.board_[r][c] = 1 + (r + c) % 5;
        g.refreshBoard();
        const auto dead = g.snapshot();
        hint->click();
        CHECK(hinted() == 0);
        cells[0][0]->click();
        cells[0][1]->click();
        CHECK(!hint->isEnabled() && !restart->isEnabled() && !cells[0][0]->isEnabled());
        // 交换与回弹在相同进度必须经过同一位置，且中间帧确实发生移动。
        auto *board = cells[0][0]->parentWidget();
        const int turn = qRound(animation->keyValues().at(1).first * animation->duration());
        animation->setCurrentTime(turn * 2 / 5);
        const auto outward = board->grab().toImage();
        animation->setCurrentTime(turn);
        CHECK(board->grab().toImage() != outward);
        animation->setCurrentTime(turn + (animation->duration() - turn) * 3 / 5);
        CHECK(board->grab().toImage() == outward);
        finish();
        checkPosition(g, dead, 0);

        const int side = cells[0][0]->width();
        auto *corner = cells[0][0];
        drag(corner, { 1, 1 });
        CHECK(corner->isChecked());
        drag(corner, {});
        CHECK(!corner->isChecked());
        drag(corner, { side, side });
        drag(corner, { -side, 0 });
        drag(corner, { 2 * side, 0 });
        mouse(corner, QEvent::MouseButtonPress);
        mouse(corner, QEvent::MouseMove, { side, 0 });
        mouse(corner, QEvent::MouseButtonRelease);
        CHECK(!corner->isDown() && g.selected_.row < 0 && g.state_ == Game::State::Ready);
        const QString initialStatus = status->text();
        mouse(corner, QEvent::MouseButtonPress);
        mouse(corner, QEvent::MouseMove, { side, 0 });
        CHECK(status->text() != initialStatus);
        QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QApplication::sendEvent(g.focusWidget(), &escape);
        mouse(corner, QEvent::MouseButtonRelease, { side, 0 });
        CHECK(status->text() == initialStatus && !corner->isDown() && g.state_ == Game::State::Ready);
        checkPosition(g, dead, 0);
        // 松手的最后一刻转向，旧邻格要回位，不能跳回静止画面。
        mouse(corner, QEvent::MouseButtonPress);
        mouse(corner, QEvent::MouseMove, { side, 0 });
        playFor(110);
        mouse(corner, QEvent::MouseButtonRelease, { 0, side });
        CHECK(animation->state() == QAbstractAnimation::Running);
        const auto redirected = board->grab().toImage();
        animation->setCurrentTime(35);
        CHECK(board->grab().toImage() != redirected);
        finish();
        checkPosition(g, dead, 0);
        for (const QPoint direction : { QPoint(1,0), QPoint(-1,0), QPoint(0,1), QPoint(0,-1) }) {
            drag(cells[1][1], direction * side);
            CHECK(!hint->isEnabled() && animation->state() == QAbstractAnimation::Running);
            finish();
            checkPosition(g, dead, 0);
        }

        // 与 turn_board 复用同一个固定盘。首个可提示坐标必然产生至少两轮消除。
        const char *rows[] = { "12345123", "23451234", "34512345", "45123451", "51234512", "34512345",
            "21345212", "12133434" };
        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                g.board_[r][c] = rows[r][c] - '0';
        g.score_ = 200;
        g.refreshBoard();
        CHECK(g.scoreLabel_->width() >= g.scoreLabel_->fontMetrics().horizontalAdvance("200"));
        const auto before = g.snapshot();
        capture("start");
        hint->click();
        CHECK(hinted() == 2 && cells[6][1]->property("hinted").toBool()
            && cells[7][1]->property("hinted").toBool());
        CHECK(status->text().contains("7行2列向下"));
        checkPosition(g, before, 0);
        capture("hint");
        cells[6][1]->click();
        CHECK(hinted() == 0 && cells[6][1]->isChecked());
        capture("selected");
        cells[7][1]->click();
        CHECK(g.state_ == Game::State::Swapping && animation->state() == QAbstractAnimation::Running);
        CHECK(!restart->isEnabled() && !hint->isEnabled() && !g.undoButton_->isEnabled());
        const auto after = g.snapshot();
        CHECK(after.score >= 290 && g.undoStack_.size() == 1);
        CHECK(animation->endValue().toInt() >= 5);
        const int clearMs = (animation->duration() - turn) / (animation->endValue().toInt() - 1);
        animation->setCurrentTime(turn + clearMs / 2);
        CHECK(g.state_ == Game::State::Resolving);
        capture("clear");
        cells[3][2]->click();
        hint->click();
        restart->click();
        g.undoButton_->click();
        CHECK(g.selected_.row == -1 && !cells[3][2]->isEnabled());
        checkPosition(g, after, 1);
        finish();
        checkPosition(g, after, 1);
        CHECK(g.undoButton_->isEnabled());
        CHECK(status->text().contains("连消") && status->text().contains(QString::number(after.score - before.score)));
        const auto smile = assistant->grab().toImage();
        playFor(310);
        CHECK(assistant->grab().toImage() != smile);
        checkPosition(g, after, 1);
        capture("settled");
        // 回放可重复，切换速度只影响时间轴，不产生新的操作。
        auto *play = g.findChild<QPushButton *>("replay");
        auto *speed = g.findChild<QComboBox *>("speed");
        CHECK(play && speed && play->isEnabled());
        const int duration = animation->duration();
        for (int index : {0, 1, 2}) {
            speed->setCurrentIndex(index);
            play->click();
            CHECK(!play->isEnabled() && !speed->isEnabled() && !restart->isEnabled());
            CHECK(animation->duration() == int(duration / speed->currentData().toDouble()));
            CHECK(g.scoreLabel_->text() == "200");
            animation->setCurrentTime(int((turn + 2.5 * clearMs) / speed->currentData().toDouble()));
            CHECK(g.state_ == Game::State::Resolving);
            CHECK(g.scoreLabel_->text() == "230");
            CHECK(g.findChild<QLabel *>("status")->text().contains("× 10 × 2"));
            if (index == 0) capture("combo");
            g.undoButton_->click();
            checkPosition(g, after, 1);
            animation->setCurrentTime(animation->duration());
            CHECK(g.state_ == Game::State::Ready && play->isEnabled());
            CHECK(g.scoreLabel_->text().toLongLong() == after.score);
            checkPosition(g, after, 1);
        }

        g.undoButton_->click();
        checkPosition(g, before, 0);
        CHECK(!g.undoButton_->isEnabled() && g.scoreLabel_->text() == "200");
        CHECK(!play->isEnabled());
        CHECK(status->text().contains("已撤销") && status->text().contains("200"));
        // 拖动覆盖此前的点选。进入邻格时只预览，松开时只结算一次。
        cells[6][0]->click();
        auto *source = cells[6][1];
        const QPoint down(0, side * 2 / 3);
        mouse(source, QEvent::MouseButtonPress);
        mouse(source, QEvent::MouseMove, { 0, side / 3 });
        playFor(110);
        capture("approach");
        mouse(source, QEvent::MouseMove, down);
        playFor(125);
        CHECK(g.state_ == Game::State::Ready);
        checkPosition(g, before, 0);
        capture("drag");
        mouse(source, QEvent::MouseButtonRelease, down);
        CHECK(animation->state() == QAbstractAnimation::Running && animation->currentTime() > 0);
        CHECK(animation->currentTime() < turn);
        capture("release");
        CHECK(g.score_ >= 290 && g.undoStack_.size() == 1 && g.selected_.row < 0);
        const auto dragged = g.snapshot();
        drag(cells[3][2], { side, 0 });
        checkPosition(g, dragged, 1);
        finish();
        checkPosition(g, dragged, 1);
        g.undoButton_->click();
        checkPosition(g, before, 0);
        hint->click();
        restart->click();
        CHECK(g.score_ == 0 && g.undoStack_.empty() && hinted() == 0);
        CHECK(status->text().contains("新棋盘"));
        capture("restart");
        CHECK(!g.findChild<QPushButton *>("rainbow") && !g.findChild<QPushButton *>("hammer"));

        // 9 种走法，第一种消 3 格，仅交换下标 12 与 17 能同时消两排。
        Game strategy(5, 5);
        const char *fixture = "4143414313113223312414411";
        for (int i = 0; i < 25; ++i)
            strategy.board_[i/5][i%5] = fixture[i] - '0';
        strategy.refreshBoard();
        const auto initial = strategy.snapshot();
        strategy.findChild<QPushButton *>("hint")->click();
        CHECK(strategy.buttons_[2][2]->property("hinted").toBool());
        CHECK(strategy.buttons_[3][2]->property("hinted").toBool());
        const auto message = strategy.findChild<QLabel *>("status")->text();
        CHECK(message.startsWith("9 ") && message.endsWith("+60"));
        checkPosition(strategy, initial, 0);

        Game small(3, 3);
        small.setAttribute(Qt::WA_DontShowOnScreen);
        small.show();
        QApplication::processEvents();
        if (qEnvironmentVariableIsSet("JEWEL_CAPTURE"))
            CHECK(small.grab().save(qEnvironmentVariable("JEWEL_CAPTURE") + "/small.png"));
        CHECK(small.buttons_[2][2]->isVisible());
        auto *smallStatus = small.findChild<QLabel *>("status");
        CHECK(smallStatus && smallStatus->width() >= smallStatus->fontMetrics().horizontalAdvance(smallStatus->text()));
        for (const auto *command : small.findChildren<QPushButton *>()) {
            if (command->property("command").toBool())
                CHECK(command->width() >= command->fontMetrics().horizontalAdvance(command->text()) + 24);
        }
        Game large(16, 16);
        large.setAttribute(Qt::WA_DontShowOnScreen);
        large.show();
        large.resize(400, 570);
        QApplication::processEvents();
        CHECK(large.buttons_[15][15]->width() >= 22);
        CHECK(large.buttons_[15][15]->width() == large.buttons_[0][0]->height());
        large.findChild<QPushButton *>("hint")->click();
        int marks = 0;
        for (auto &row : large.buttons_)
            for (auto *tile : row)
                marks += tile->property("hinted").toBool();
        CHECK(marks == 2);
        if (qEnvironmentVariableIsSet("JEWEL_CAPTURE"))
            CHECK(large.grab().save(qEnvironmentVariable("JEWEL_CAPTURE") + "/large.png"));
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    TurnTest::run();
}
