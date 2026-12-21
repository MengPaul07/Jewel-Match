#include "game.h"
#include <QApplication>
#include <QPushButton>
#include <cstdio>
#include <cstdlib>

// Release 构建也执行每条检查，并输出失败的表达式。
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (false)

// 仅测试程序链接这些替身。指定匹配位置、轮数及消除数量，隔离棋盘算法。
static int row, col, remaining, scans, removed, fills, shuffles;
static int count = 4;
static bool dead, rescue, twoRounds;

void Game::generateBoard()
{
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            board_[r][c] = (r + c) % 5 + 1;
}

bool Game::findMatches(bool (&marked)[MaxSize][MaxSize]) const
{
    ++scans;
    for (auto &line : marked)
        for (bool &cell : line)
            cell = false;
    marked[row][col] = remaining > 0;
    return remaining > 0;
}

// 在实际结算路径中尝试重入，验证锁定期间历史和分数不变。
int Game::removeMatches(const bool (&marked)[MaxSize][MaxSize])
{
    CHECK(marked[row][col] && state_ == State::Resolving);
    const int depth = undoStack_.size();
    const auto score = score_;
    undo();
    newGame();
    trySwap({0, 0}, {0, 1});
    CHECK(state_ == State::Resolving && depth == undoStack_.size() && score == score_);
    ++removed;
    --remaining;
    board_[2][2] = 0;
    return twoRounds && remaining == 1 ? 3 : count;
}

void Game::dropAndFill(const Pins &)
{
    ++fills;
    board_[2][2] = 5;
}

bool Game::hasValidMove() { return !dead; }

bool Game::shuffleBoard()
{
    ++shuffles;
    board_[1][1] = 5;
    return rescue;
}

struct TurnTest {
    // 比对每个有效格、分数、历史深度和输入状态。
    static void verify(const Game &g, const Game::Snapshot &s, int depth)
    {
        CHECK(g.state_ == Game::State::Ready && g.score_ == s.score);
        CHECK(g.undoStack_.size() == depth);
        for (int r = 0; r < g.rows_; ++r)
            for (int c = 0; c < g.cols_; ++c)
                CHECK(g.board_[r][c] == s.board[r][c]);
    }

    // 检查通用压栈、溢出覆盖、绕回后出入栈及容量为一的情况。
    static void stack()
    {
        Stack<int, 3> s;
        int n = -1;
        CHECK(!s.pop(n) && !s.top(n) && n == -1);
        CHECK(s.push(1) && s.push(2) && s.push(3) && !s.push(4));
        for (int i = 4; i <= 20; ++i)
            s.pushRecent(i);
        CHECK(s.top(n) && n == 20 && s.size() == 3);
        CHECK(s.pop(n) && n == 20 && s.push(21));
        for (int expected : {21, 19, 18})
            CHECK(s.pop(n) && n == expected);
        Stack<int, 1> one;
        one.pushRecent(1);
        one.pushRecent(2);
        CHECK(one.pop(n) && n == 2);
    }

    // 在最大矩形盘的四边试换，第二个交换点命中也应有效。
    static void bounds()
    {
        Game g(16, 7);
        const auto start = g.snapshot();
        remaining = 1;
        for (Game::Cell bad : {Game::Cell{-1,0}, {16,0}, {0,-1}, {0,7}, {0,0}, {1,1}, {0,2}}) {
            g.trySwap({0,0}, bad);
            g.trySwap(bad, {0,0});
        }
        for (int gem : {0, 1, -1, 7}) {
            g.board_[0][1] = gem;
            g.trySwap({0,0}, {0,1});
        }
        g.board_[0][1] = 2;
        CHECK(scans == 0);
        verify(g, start, 0);
        for (int r : {0, 15}) {
            for (int c : {0, 6}) {
                for (Game::Cell next : {Game::Cell{r, c ? 5 : 1}, {r ? 14 : 1, c}}) {
                    row = next.row;
                    col = next.col;
                    remaining = 1;
                    g.trySwap({r,c}, next);
                    CHECK(g.score_ == 40 && g.undoStack_.size() == 1);
                    g.undo();
                    verify(g, start, 0);
                }
            }
        }
    }

    // 用独立进程运行各场景，避免替身状态相互影响。
    static void run(const QString &name)
    {
        if (name == "stack") return stack();
        if (name == "bounds") return bounds();
        Game g(3, 3);
        const auto start = g.snapshot();
        auto play = [&](int rounds) {
            remaining = rounds;
            g.trySwap({0,0}, {0,1});
            CHECK(g.state_ == Game::State::Ready);
        };
        if (name == "rollback") {
            play(1);
            const auto saved = g.snapshot();
            play(0);
            verify(g, saved, 1);
            row = 2;
            play(1);
            verify(g, saved, 1);
            row = 0;
            for (int invalid : {-1, 0, 1, 2, 10}) {
                count = invalid;
                play(1);
                verify(g, saved, 1);
            }
            g.undo();
            verify(g, start, 0);
        } else if (name == "cascade") {
            twoRounds = true;
            play(2);
            CHECK(g.score_ == 110 && g.undoStack_.size() == 1);
            CHECK(scans == 3 && removed == 2 && fills == 2 && shuffles == 0);
            CHECK(g.board_[0][0] == 2 && g.board_[0][1] == 1);
            g.undo();
            verify(g, start, 0);
            g.score_ = 2147483640LL;
            play(1);
            CHECK(g.score_ == 2147483680LL);
            g.undo();
            CHECK(g.score_ == 2147483640LL);
        } else if (name == "limit") {
            play(100);
            CHECK(g.score_ == 202000 && removed == 100);
            const auto saved = g.snapshot();
            play(101);
            CHECK(removed == 200 && fills == 200);
            verify(g, saved, 1);
            g.undo();
            verify(g, start, 0);
        } else if (name == "shuffle") {
            dead = true;
            play(1);
            verify(g, start, 0);
            rescue = true;
            play(1);
            CHECK(shuffles == 2 && g.board_[1][1] == 5 && g.score_ == 40);
            g.undo();
            verify(g, start, 0);
        } else if (name == "history") {
            for (int i = 0; i < 33; ++i) play(1);
            CHECK(g.score_ == 1320 && g.undoStack_.full());
            play(0);
            play(101);
            for (int i = 32; i >= 1; --i) {
                g.undo();
                CHECK(g.score_ == 40 * i && g.board_[0][0] == 1 + i % 2);
            }
            g.undo();
            CHECK(g.score_ == 40 && g.undoStack_.empty());
            play(1);
            g.newGame();
            verify(g, start, 0);
        } else if (name == "input") {
            remaining = 2;
            twoRounds = true;
            g.buttons_[0][0]->click();
            CHECK(g.buttons_[0][0]->isChecked());
            g.buttons_[0][1]->click();
            CHECK(g.score_ == 110 && g.undoButton_->isEnabled());
            CHECK(!g.buttons_[0][0]->isChecked());
            g.undoButton_->click();
            verify(g, start, 0);
            CHECK(!g.undoButton_->isEnabled());
        } else {
            CHECK(false);
        }
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    TurnTest::run(app.arguments().value(1));
}
