#include "game.h"
#include <QApplication>
#include <QPushButton>
#include <cstdio>
#include <cstdlib>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (false)

// 本目标直接链接正式棋盘和窗口，使用已有的测试友元读取回合结果。
struct TurnTest {
    // 检查每个格子，避免只比较分数而漏掉盘面变化。
    static void restored(const Game &g, const Game::Snapshot &before)
    {
        CHECK(g.state_ == Game::State::Ready && g.undoStack_.empty());
        CHECK(g.score_ == before.score);
        for (int r = 0; r < g.rows_; ++r)
            for (int c = 0; c < g.cols_; ++c)
                CHECK(g.board_[r][c] == before.board[r][c]);
    }

    // 稳定可玩的棋盘必须已补满，没有现成匹配，并且存在下一步。
    static void stable(Game &g)
    {
        bool marked[Game::MaxSize][Game::MaxSize]{};
        CHECK(!g.findMatches(marked) && g.hasValidMove());
        for (int r = 0; r < g.rows_; ++r)
            for (int c = 0; c < g.cols_; ++c)
                CHECK(g.board_[r][c] >= 1 && g.board_[r][c] <= 5);
    }

    static void run()
    {
        Game g;
        bool marked[Game::MaxSize][Game::MaxSize]{};
        for (int i = 0; i < 20; ++i) {
            g.newGame();
            stable(g);
        }

        // 用循环排列构造无三连盘，沿四边交换后都应回退。
        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                g.board_[r][c] = 1 + (r + c) % 5;
        const auto original = g.snapshot();
        for (int edge : {0, 7}) {
            g.trySwap({edge,0}, {edge,1});
            restored(g, original);
            g.trySwap({0,edge}, {1,edge});
            restored(g, original);
        }

        // 固定死盘洗牌后，检查宝石数量及合法步，再还原供下一个场景使用。
        CHECK(!g.hasValidMove());
        restored(g, original);
        int balance[6]{};
        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                ++balance[g.board_[r][c]];
        CHECK(g.shuffleBoard());
        stable(g);
        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                --balance[g.board_[r][c]];
        for (int n : balance)
            CHECK(n == 0);
        g.restore(original);

        // 中心与四邻同色，横纵两个三连共五格。
        for (int i = 2; i <= 4; ++i)
            g.board_[3][i] = g.board_[i][3] = 2;
        CHECK(g.findMatches(marked));
        CHECK(g.removeMatches(marked) == 5);
        const auto cleared = g.snapshot();
        g.dropAndFill();
        // 由下向上跳过空格，核对每列原有宝石的相对顺序和落点。
        for (int c = 0; c < 8; ++c) {
            int dest = 7;
            for (int r = 7; r >= 0; --r) {
                if (cleared.board[r][c] != 0) {
                    CHECK(g.board_[dest][c] == cleared.board[r][c]);
                    --dest;
                }
            }
        }
        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                CHECK(g.board_[r][c] >= 1 && g.board_[r][c] <= 5);

        // 交换底部第二列。底行前三个 1 消除后，上方的 3 落下与右侧两个 3 连成第二轮。
        const char *rows[] = {"12345123", "23451234", "34512345", "45123451",
                              "51234512", "34512345", "21345212", "12133434"};
        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                g.board_[r][c] = rows[r][c] - '0';
        stable(g);
        g.score_ = 200;
        g.refreshBoard();
        const auto before = g.snapshot();
        for (int i = 0; i < 20; ++i) {
            g.buttons_[6][1]->click();
            g.buttons_[7][1]->click();
            // 随机补充可能形成额外匹配，最低增量为 30 + 60。
            CHECK(g.score_ >= 290 && g.undoStack_.size() == 1);
            stable(g);
            g.undoButton_->click();
            restored(g, before);
        }
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    TurnTest::run();
}
