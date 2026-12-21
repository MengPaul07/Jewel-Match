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
        CHECK(g.inventory_ == before.inventory);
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
                CHECK(g.board_[r][c] >= 1 && g.board_[r][c] <= Game::Orb);
    }

    static void run()
    {
        Game g;
        CHECK(g.inventory_ == Game::StarterKit);
        Game::Marks mask{};
        auto area = [&](Game::Tool tool, int row, int col) {
            CHECK(g.markTool(tool, {row, col}, mask));
            int count = 0;
            for (int r = 0; r < 8; ++r)
                for (int c = 0; c < 8; ++c)
                    count += mask[r][c];
            return count;
        };
        CHECK(area(Game::Hammer, 0, 0) == 1);
        CHECK(area(Game::Bomb, 0, 0) == 4);
        CHECK(area(Game::Bomb, 3, 0) == 6);
        CHECK(area(Game::Bomb, 3, 3) == 9);
        CHECK(area(Game::Cross, 3, 3) == 15);
        CHECK(area(Game::Rainbow, 0, 0) == 1);
        const auto initial = g.snapshot();
        g.useTool(Game::Hammer, {-1, 2});
        g.useTool(Game::Rainbow, {1, 1});
        CHECK(g.board_[1][1] == Game::Orb && g.score_ == 0 && g.undoStack_.size() == 1);
        CHECK(g.inventory_[Game::Rainbow] == 0 && !g.markTool(Game::Rainbow, {0,0}, mask));
        g.useTool(Game::Rainbow, {2, 2});
        CHECK(g.board_[2][2] == initial.board[2][2] && g.undoStack_.size() == 1);
        g.undo();
        restored(g, initial);
        for (auto tool : { Game::Hammer, Game::Bomb, Game::Cross }) {
            const auto stock = g.inventory_[tool];
            for (int n = 1; n <= stock; ++n) {
                const auto score = g.score_;
                const int size = area(tool, 4, 4);
                g.useTool(tool, {4, 4});
                CHECK(g.score_ >= score + 10 * size && g.inventory_[tool] == stock - n);
                stable(g);
            }
            const auto spent = g.snapshot();
            g.useTool(tool, {4, 4});
            CHECK(g.score_ == spent.score && g.inventory_[tool] == 0 && g.undoStack_.size() == stock);
            while (!g.undoStack_.empty())
                g.undo();
            restored(g, initial);
        }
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
        g.board_[0][0] = Game::Orb;
        CHECK(g.hasValidMove());
        g.board_[0][1] = g.board_[0][2] = Game::Orb;
        CHECK(!g.findMatches(marked) && !g.markTool(Game::Rainbow, {0,0}, mask));
        const auto twoOrbs = g.snapshot();
        g.trySwap({0, 0}, {0, 1});
        restored(g, twoOrbs);
        g.restore(original);
        // 稳定循环盘每列有普通宝石，彩虹球可双向交换任一种颜色，无须三连。
        for (int color = 1; color <= 5; ++color) {
            const int x = color - 1;
            g.board_[1][x] = Game::Orb;
            const auto ready = g.snapshot();
            int count = 0;
            for (const auto &line : ready.board)
                for (int gem : line)
                    count += gem == color;
            for (int start : {0, 1}) {
                g.trySwap({start, x}, {1-start, x});
                CHECK(g.score_ >= 10 * (count + 1) && g.undoStack_.size() == 1);
                CHECK(g.inventory_ == ready.inventory);
                stable(g);
                g.undo();
                restored(g, ready);
            }
            g.restore(original);
        }
        // 五连落点不受拖动方向影响；纵向五连下方有空位时，新球也不能掉走。
        const char *five[] = { "11211234", "23151234", "34512345", "45123451",
            "51234512", "34512345", "21345212", "12133434" };
        for (bool vertical : {false, true}) {
            for (int r = 0; r < 8; ++r)
                for (int c = 0; c < 8; ++c)
                    g.board_[r][c] = (vertical ? five[c][r] : five[r][c]) - '0';
            stable(g);
            const auto ready = g.snapshot();
            const Game::Cell dest = vertical ? Game::Cell{2,0} : Game::Cell{0,2};
            const Game::Cell src = vertical ? Game::Cell{2,1} : Game::Cell{1,2};
            for (bool reverse : {false, true}) {
                g.trySwap(reverse ? dest : src, reverse ? src : dest);
                CHECK(g.board_[dest.row][dest.col] == Game::Orb && g.inventory_ == ready.inventory);
                CHECK(g.score_ >= 50 && g.undoStack_.size() == 1);
                stable(g);
                g.undo();
                restored(g, ready);
            }
        }
        g.restore(original);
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
        CHECK(g.countFives() == 0);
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

        g.restore(original);
        for (int i = 0; i < 6; ++i)
            g.board_[3][i] = 4;
        CHECK(g.countFives() == 1);
        for (int i = 0; i < 5; ++i)
            g.board_[i][3] = 4;
        CHECK(g.countFives() == 2);
        Game::Pins pins;
        CHECK(g.countFives(&pins, {3,3}, {3,4}) == 2 && pins.count() == 2);
        g.restore(original);
        for (int i = 0; i < 5; ++i)
            g.board_[i][3] = 4;
        CHECK(g.countFives() == 1);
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
