#include "game.h"
#include <QApplication>
#include <QComboBox>
#include <QEventLoop>
#include <QKeyEvent>
#include <QLabel>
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
    static void checkPosition(const Game &g, const Game::Snapshot &expected, int depth)
    {
        CHECK(g.score_ == expected.score && g.undoStack_.size() == depth);
        for (int r = 0; r < g.rows_; ++r)
            for (int c = 0; c < g.cols_; ++c)
                CHECK(g.board_[r][c] == expected.board[r][c]);
    }

    static void run()
    {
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
        auto capture = [&](const QString &name) {
            if (qEnvironmentVariableIsSet("JEWEL_CAPTURE"))
                CHECK(g.grab().save(qEnvironmentVariable("JEWEL_CAPTURE") + "/" + name + ".png"));
        };

        g.setAttribute(Qt::WA_DontShowOnScreen);
        g.show();
        QApplication::processEvents();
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
        finish();
        checkPosition(g, dead, 0);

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
        animation->setCurrentTime(animation->duration() * 3 / (2 * animation->endValue().toInt()));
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
            animation->setCurrentTime(animation->duration() * 7 / (2 * animation->endValue().toInt()));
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
        CHECK(!play->isEnabled());
        CHECK(!g.undoButton_->isEnabled() && g.scoreLabel_->text() == "200");
        hint->click();
        restart->click();
        CHECK(g.score_ == 0 && g.undoStack_.empty() && hinted() == 0);
        capture("restart");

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
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    TurnTest::run();
}
