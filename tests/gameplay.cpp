#include "game.h"
#include <QApplication>
#include <QSettings>
#include <QTemporaryDir>
#include <QElapsedTimer>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// 与已有测试保持一致。即使在 Release 下也执行检查，失败时由 CTest 输出行号和条件。
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (false)

// 独立的测试程序复用 Game 已声明的友元，直接调用正式交换、消除和撤销代码。
// 窗口保持隐藏，跳过动画等待。坐标从 0 开始，依次表示行和列。
struct TurnTest {
    using Cell = Game::Cell;

    static bool matched(const Game &g)
    {
        bool marked[Game::MaxSize][Game::MaxSize]{};
        return g.findMatches(marked);
    }

    static void checkStable(Game &g)
    {
        CHECK(g.state_ == Game::State::Ready);
        CHECK(!matched(g));
        CHECK(g.hasValidMove());
        for (int r = 0; r < g.rows_; ++r)
            for (int c = 0; c < g.cols_; ++c)
                CHECK(g.board_[r][c] >= 1 && g.board_[r][c] <= Game::Orb);
    }

    // 快照只保存棋盘和分数，栈深需要单独核对。逐格比较可以发现位置互换但总数不变的错误。
    static void checkSame(const Game &g, const Game::Snapshot &before, int depth)
    {
        CHECK(g.state_ == Game::State::Ready);
        CHECK(g.score_ == before.score);
        CHECK(g.undoStack_.size() == depth);
        for (int r = 0; r < g.rows_; ++r)
            for (int c = 0; c < g.cols_; ++c)
                CHECK(g.board_[r][c] == before.board[r][c]);
    }

    // 循环排列使每行、每列相邻宝石不同。再把左上角改成 1 2 1 / 1 1 4。
    // 交换 (0,1) 和 (1,1) 后首行形成 1 1 1，可通过真实回合建立非空历史。
    static void prepare(Game &g)
    {
        for (int r = 0; r < g.rows_; ++r)
            for (int c = 0; c < g.cols_; ++c)
                g.board_[r][c] = 1 + (r + c) % 5;
        g.board_[0][2] = g.board_[1][0] = g.board_[1][1] = 1;
        checkStable(g);
    }

    static void playFirst(Game &g)
    {
        g.trySwap({0, 1}, {1, 1});
        // 补充宝石可能触发额外连消，只要求首轮至少三格且整步仅记录一次。
        CHECK(g.score_ >= 30 && g.undoStack_.size() == 1);
        checkStable(g);
    }

    static void rollback(Game &g)
    {
        prepare(g);
        const auto initial = g.snapshot();
        playFirst(g);
        const auto before = g.snapshot();
        // 首回合补充随机，固定坐标可能恰好能消除。先试换再复原，挑出一对异色且无匹配的邻格。
        // 这样可确保真正走到交换后的回滚分支，避免同色宝石提前返回造成误判。
        for (int r = 0; r < g.rows_; ++r) {
            for (int c = 0; c + 1 < g.cols_; ++c) {
                int &a = g.board_[r][c], &b = g.board_[r][c+1];
                if (a == b) continue;
                qSwap(a, b);
                const bool valid = matched(g);
                qSwap(a, b);
                if (valid) continue;
                g.trySwap({r, c}, {r, c+1});
                checkSame(g, before, 1);
                // 栈深相同也可能覆盖了旧快照，实际撤销才能验证内容仍然正确。
                g.undo();
                checkSame(g, initial, 0);
                return;
            }
        }
        CHECK(false); // 没有执行无效交换时不能把本用例计为通过。
    }

    static void nonadjacent(Game &g)
    {
        prepare(g);
        const auto before = g.snapshot();
        // 三个来源分别是对角、同一行远端、同一列远端，宝石均为 1。
        // 若漏掉邻接检查，换入首行的 2 所在位置就会三连，不会被普通无匹配回退掩盖。
        for (Cell donor : {Cell{1,0}, Cell{0,5}, Cell{4,1}}) {
            CHECK(g.board_[donor.row][donor.col] == 1);
            g.trySwap({0,1}, donor);
            checkSame(g, before, 0);
        }
    }

    static void boundaries(Game &g)
    {
        // 将每条边看作一条线。两个端点分别对应两个角，中点覆盖普通边格。
        // 同一个角会沿两个正交方向各测一次，共 4 × 3 = 12 次向内交换。
        const int last = g.rows_ - 1;
        CHECK(g.rows_ == g.cols_);
        for (bool horizontal : {true, false}) {
            for (int edge : {0, last}) {
                for (int pos : {0, last/2, last}) {
                    auto cell = [horizontal](int line, int offset) {
                        return horizontal ? Cell{line, offset} : Cell{offset, line};
                    };
                    const Cell a = cell(edge, pos);
                    const Cell b = cell(edge == 0 ? 1 : last-1, pos);
                    std::fprintf(stderr, "(%d,%d) -> (%d,%d)\n", a.row, a.col, b.row, b.col);
                    // 从无三连的循环盘开始，先验证边界无效交换能回退。
                    for (int r = 0; r <= last; ++r)
                        for (int c = 0; c <= last; ++c)
                            g.board_[r][c] = 1 + (r + c) % 5;
                    const auto plain = g.snapshot();
                    g.trySwap(a, b);
                    checkSame(g, plain, 0);

                    // 沿边放置两颗与内侧宝石同色的宝石，换入后必定三连。
                    // 要求确实得分，防止代码把所有边界操作直接拒绝也能通过测试。
                    const int step = pos == last ? -1 : 1;
                    for (int k : {1, 2}) {
                        const Cell p = cell(edge, pos + step*k);
                        g.board_[p.row][p.col] = g.board_[b.row][b.col];
                    }
                    CHECK(!matched(g));
                    const auto before = g.snapshot();
                    g.trySwap(a, b);
                    CHECK(g.score_ >= before.score + 30 && g.undoStack_.size() == 1);
                    checkStable(g);
                    g.undo();
                    checkSame(g, before, 0);
                }
            }
        }
    }

    // 每轮补充的宝石是随机的，不能预先写死 33 对坐标。只试右邻和下邻，
    // 就能遍历所有正交相邻的组合，且每对只检查一次。试换后先恢复原盘，
    // 再交给 trySwap 正式结算，保证每轮只产生一次真实的得分和入栈操作。
    static void playValidMove(Game &g)
    {
        const auto oldScore = g.score_;
        for (int r = 0; r < g.rows_; ++r) {
            for (int c = 0; c < g.cols_; ++c) {
                for (Cell next : {Cell{r, c + 1}, Cell{r + 1, c}}) {
                    if (next.row >= g.rows_ || next.col >= g.cols_) continue;
                    int &a = g.board_[r][c];
                    int &b = g.board_[next.row][next.col];
                    if (a == b) continue;
                    qSwap(a, b);
                    const bool valid = matched(g);
                    qSwap(a, b);
                    if (!valid) continue;

                    g.trySwap({r, c}, next);
                    // 满栈后深度不再增加，因此还要检查分数，防止把被拒绝的第 33 步算作成功。
                    CHECK(g.score_ >= oldScore + 30);
                    checkStable(g);
                    return;
                }
            }
        }
        CHECK(false); // 稳定可玩的棋盘必须至少存在一种合法交换。
    }

    static void undoCapacity(Game &g)
    {
        // 按验收要求固定为 32，避免生产代码误改容量时测试也跟着改变预期。
        constexpr int capacity = 32;
        prepare(g);
        CHECK(g.undoStack_.empty() && g.score_ == 0);

        // 用独立数组记录实际盘面，不能从待验证的撤销栈读取期望值。
        // before[0] 是初盘，before[i] 是完成 i 步后的状态，即第 i+1 步交换前的快照。
        Game::Snapshot before[capacity + 1];
        for (int i = 0; i <= capacity; ++i) {
            std::fprintf(stderr, "move %d\n", i + 1);
            before[i] = g.snapshot();
            playValidMove(g);
            const int expected = i < capacity ? i + 1 : capacity;
            CHECK(g.undoStack_.size() == expected);
            CHECK(g.undoStack_.full() == (expected == capacity));
        }

        // 第 33 次入栈应淘汰初盘，保留 before[1] 到 before[32]。
        // 按后进先出顺序逐次核对全部格子、累计得分、剩余栈深和可操作状态。
        for (int i = capacity; i >= 1; --i) {
            std::fprintf(stderr, "undo %d\n", capacity - i + 1);
            g.undo();
            checkSame(g, before[i], i - 1);
        }
        CHECK(g.undoStack_.empty());
        CHECK(g.score_ > before[0].score);
        // 空栈再撤销一次，应停在第一步完成后的状态，不能读回被覆盖的初盘。
        g.undo();
        checkSame(g, before[1], 0);

        // 经历栈底移动和清空后，再验证栈能重新使用，且重开会丢弃刚写入的历史。
        playValidMove(g);
        CHECK(g.undoStack_.size() == 1);
        g.newGame();
        CHECK(g.score_ == 0 && g.undoStack_.empty());
        checkStable(g);
        const auto fresh = g.snapshot();
        g.undo();
        checkSame(g, fresh, 0);
    }

    // 只在指定场景中使用固定补充序列。每次下落前记录真实空位，
    // 以便区分“先消 3 格再消 4 格”和其他碰巧得分相同的情况。
    inline static const char *refill = nullptr;
    inline static int round = 0;
    inline static bool cascade = false;

    static void checkHoles(const Game &g)
    {
        if (!refill) return;
        ++round;
        CHECK(round <= (cascade ? 2 : 1));
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                const bool expected = cascade
                    ? (round == 1 ? r == 7 && c < 3 : r == 0 && c < 4)
                    : ((r == 3 && c >= 2 && c <= 4) || (c == 3 && (r == 4 || r == 5)));
                CHECK((g.board_[r][c] == 0) == expected);
            }
        }
        CHECK(g.score_ == (cascade ? (round == 1 ? 30 : 110) : 50));
    }

    static void lines(Game &g)
    {
        // 以 (3,3) 为中心分别构造横线、竖线、十字。位 1 表示横向，位 2 表示纵向。
        for (int mode : {1, 2, 3}) {
            for (int r = 0; r < 8; ++r)
                for (int c = 0; c < 8; ++c)
                    g.board_[r][c] = 1 + (r + c) % 5;
            for (int i = 2; i <= 4; ++i) {
                if (mode & 1) g.board_[3][i] = 2;
                if (mode & 2) g.board_[i][3] = 2;
            }
            const auto before = g.snapshot();
            bool marks[Game::MaxSize][Game::MaxSize]{};
            CHECK(g.findMatches(marks));
            for (int r = 0; r < 8; ++r)
                for (int c = 0; c < 8; ++c) {
                    const bool target = ((mode & 1) && r == 3 && c >= 2 && c <= 4)
                                     || ((mode & 2) && c == 3 && r >= 2 && r <= 4);
                    CHECK(marks[r][c] == target);
                }
            // 交点只入队一次，移除后其余位置必须逐格保持原值。
            CHECK(g.removeMatches(marks) == (mode == 3 ? 5 : 3));
            for (int r = 0; r < 8; ++r)
                for (int c = 0; c < 8; ++c)
                    CHECK(g.board_[r][c] == (marks[r][c] ? 0 : before.board[r][c]));
        }
    }

    static void scoring(Game &g, bool twoRounds)
    {
        // 十字中心的四邻已同色，不能直接由相邻交换补入中心。
        // 因此用 T 形验证真实回合的交叉计分：(2,3) 的 1 下移到 (3,3)。
        const char *tee[] = {"12345123","23451234","34512345","45121451",
                             "51214512","12315123","23451234","34512345"};
        const char *teeEnd[] = {"12345123","23325234","34411345","45542451",
                                "51254512","12325123","23451234","34512345"};
        // 连消盘交换 (6,1) 与 (7,1)，底行左三格先消除。前三列下落后，
        // 顶端补入 444，与原第四列顶部的 4 相连。第二轮补入 1234 后停止。
        const char *chain[] = {"12345123","23451234","34512345","45123451",
                               "51234512","34512345","21345212","12123434"};
        const char *chainEnd[] = {"12345123","12351234","23412345","34523451",
                                  "45134512","51212345","34545212","22323434"};
        const auto start = twoRounds ? chain : tee;
        const auto end = twoRounds ? chainEnd : teeEnd;
        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                g.board_[r][c] = start[r][c] - '0';
        checkStable(g);
        const auto before = g.snapshot();
        cascade = twoRounds;
        round = 0;
        // 正式算法从左到右逐列补齐，同列先填较低的空格。
        refill = twoRounds ? "4441234" : "31245";
        if (twoRounds) g.trySwap({6,1}, {7,1});
        else g.trySwap({2,3}, {3,3});
        CHECK(*refill == 0 && round == (twoRounds ? 2 : 1));
        refill = nullptr;
        CHECK(g.score_ == (twoRounds ? 110 : 50));
        CHECK(g.undoStack_.size() == 1);
        checkStable(g);
        // 固定终盘逐格验证重力下落顺序、补充位置及未参与消除的列。
        for (int r = 0; r < 8; ++r)
            for (int c = 0; c < 8; ++c)
                CHECK(g.board_[r][c] == end[r][c] - '0');
        g.undo();
        checkSame(g, before, 0);
    }

    static void transition(Game &g)
    {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,dir.path());
        g.show();
        for (int id : {3,4,10}) {
            g.stage_.id = id;
            g.newGame();
            g.stage_.used = 15;
            g.stage_.cleared = g.stage_.target()-1;
            g.stage_.ice.reset();
            g.stage_.ice.set(0);
            g.armed_ = Game::Hammer;
            QEventLoop loop;
            QTimer poll;
            QElapsedTimer elapsed, visible;
            elapsed.start();
            bool clicked = false;
            QObject::connect(&poll,&QTimer::timeout,&g,[&] {
                CHECK(elapsed.elapsed() < 8000);
                if (auto *dlg = QApplication::activeModalWidget()) {
                    if (!visible.isValid()) visible.start();
                    if (visible.elapsed() < 350 || clicked) return;
                    CHECK(dlg->windowTitle() == "挑战成功");
                    CHECK(dlg->windowOpacity() > .95);
                    clicked = true;
                    dlg->findChild<QPushButton*>()->click();
                } else if (clicked && g.stage_.id == id%10+1) loop.quit();
            });
            poll.start(25);
            g.buttons_[0][0]->click();
            loop.exec();
            CHECK(g.stage_.used == 0 && g.buttons_[0][0]->isEnabled());
            g.buttons_[0][0]->click();
            CHECK(g.selected_.row == 0);
        }
    }

    static void retry(Game &g)
    {
        for (int scenario : {0,1,2}) {
            g.stage_.id = 6;
            g.bonus_ = Game::NoTool;
            g.newGame();
            g.stage_.used = 19;
            g.stage_.cleared = g.stage_.target() + (scenario == 1 ? 4 : -5);
            g.stage_.ice.reset();
            if (scenario != 2) g.stage_.ice.set(3);
            bool seen = false;
            QTimer::singleShot(qEnvironmentVariableIsSet("JEWEL_PREVIEW") ? 950 : 60,[&]{
                auto *dlg = QApplication::activeModalWidget();
                CHECK(dlg && dlg->windowTitle() == "步数用完");
                QString message;
                for (auto *line : dlg->findChildren<QLabel*>())
                    if (line->text().startsWith("还差")) message = line->text();
                CHECK(message == (scenario == 0 ? "还差 5 颗宝石、1 块冰" :
                    scenario == 1 ? "还差 1 块冰" : "还差 5 颗宝石"));
                if (qEnvironmentVariableIsSet("JEWEL_PREVIEW"))
                    dlg->grab().save(QString("build/retry%1.png").arg(scenario));
                seen = true;
                dlg->findChild<QPushButton*>()->click();
            });
            g.finishStage();
            CHECK(seen && g.stage_.id == 6 && g.stage_.used == 0 && g.extra_ == 3);
        }
    }

    static void victory(Game &g)
    {
        for (int id : {1,10}) {
            g.stage_.id = id;
            g.stage_.used = 8;
            g.score_ = 1260;
            bool seen = false;
            QTimer::singleShot(qEnvironmentVariableIsSet("JEWEL_PREVIEW") ? 950 : 60, [&] {
                auto *dlg = QApplication::activeModalWidget();
                CHECK(dlg && dlg->windowTitle() == "挑战成功");
                auto *button = dlg->findChild<QPushButton*>();
                CHECK(button && button->text() == (id == 10 ? "重新挑战第一关" : "进入第 2 关"));
                if (qEnvironmentVariableIsSet("JEWEL_PREVIEW"))
                    dlg->grab().save(QString("build/victory%1.png").arg(id));
                seen = true;
                button->click();
            });
            g.showVictory("爆破弹 +1", id==1 ? QStringList{"初航者","十步闪耀"} : QStringList{});
            CHECK(seen);
        }
    }

    static void progress(Game &g)
    {
        g.stage_.id = 10;
        g.newGame();
        auto *panel = g.findChild<QWidget*>("missionProgress");
        CHECK(panel && !panel->isHidden());
        CHECK(panel->accessibleName().contains("0/11"));
        auto before = g.snapshot();
        g.stage_.cleared = 38;
        g.stage_.used = 13;
        for (int i=0;i<64 && g.stage_.ice.count()>3;++i) g.stage_.ice.reset(i);
        g.refreshBoard();
        CHECK(panel->accessibleName().contains("38/56"));
        CHECK(panel->accessibleName().contains("8/11"));
        if (qEnvironmentVariableIsSet("JEWEL_PREVIEW")) {
            g.show();
            for (int w : {384,584}) {
                g.resize(w,w+310);
                QApplication::processEvents();
                g.grab().save(QString("build/mission%1.png").arg(w));
            }
            g.hide();
        }
        g.restore(before);
        CHECK(panel->accessibleName().contains("0/56"));
        g.stage_.id = 0;
        g.newGame();
        CHECK(panel->isHidden());
    }

    static void journey(Game &g)
    {
        for (int id = 1; id <= 10; ++id) {
            g.stage_.id = id;
            g.bonus_ = Game::NoTool;
            g.newGame();
            CHECK(g.stage_.ice.count() == size_t(id + 1));
            CHECK(g.extra_ == 3 && !g.stage_.won());
            g.stage_.cleared = g.stage_.target()-1;
            auto ice = g.stage_.ice;
            int i = id*7 % 64;
            g.useTool(Game::Hammer,{i/8,i%8});
            CHECK(g.stage_.used == 1 && !g.stage_.ice[i]);
            CHECK(g.stage_.cleared >= g.stage_.target());
            g.undo();
            CHECK(g.stage_.ice == ice && g.stage_.used == 0 && !g.rewind_);
            g.stage_.ice.reset();
            CHECK(!g.stage_.won());
            ++g.stage_.cleared;
            CHECK(g.stage_.won());
            g.stage_.used = 10;
            CHECK(g.stage_.medals() == (19 | (id == 10 ? 32 : 0)));
            g.stage_.used = 11;
            g.stage_.tools = 3;
            g.stage_.combo = 3;
            CHECK(g.stage_.medals() == (13 | (id == 10 ? 32 : 0)));
        }
    }

    static void restart(Game &g)
    {
        prepare(g);
        playFirst(g);
        g.newGame();
        CHECK(g.score_ == 0 && g.undoStack_.empty());
        checkStable(g);
        // 重开后再次撤销应保持新盘，不能恢复上一局的历史。
        const auto fresh = g.snapshot();
        g.undo();
        checkSame(g, fresh, 0);
    }
};

#include <QRandomGenerator>
#include <QDialog>

#include <QTimer>

void gameplayBeforeDrop(const Game &g) { TurnTest::checkHoles(g); }

int gameplayRefill(int types)
{
    if (!TurnTest::refill) return QRandomGenerator::global()->bounded(1, types + 1);
    CHECK(*TurnTest::refill >= '1' && *TurnTest::refill <= '0' + types);
    return *TurnTest::refill++ - '0';
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (argc != 2) return 2;
    Game g;
    if (std::strcmp(argv[1], "rollback") == 0) TurnTest::rollback(g);
    else if (std::strcmp(argv[1], "boundaries") == 0) TurnTest::boundaries(g);
    else if (std::strcmp(argv[1], "nonadjacent") == 0) TurnTest::nonadjacent(g);
    else if (std::strcmp(argv[1], "restart") == 0) TurnTest::restart(g);
    else if (std::strcmp(argv[1], "undo_capacity") == 0) TurnTest::undoCapacity(g);
    else if (std::strcmp(argv[1], "lines") == 0) TurnTest::lines(g);
    else if (std::strcmp(argv[1], "intersection") == 0) TurnTest::scoring(g, false);
    else if (std::strcmp(argv[1], "cascade") == 0) TurnTest::scoring(g, true);
    else if (std::strcmp(argv[1], "journey") == 0) TurnTest::journey(g);
    else if (std::strcmp(argv[1], "wall") == 0) {
        bool opened = false;
        for (auto *btn : g.findChildren<QPushButton*>()) {
            if (!btn->text().contains("成就墙")) continue;
            QTimer::singleShot(50, [&] {
                auto *dlg = qobject_cast<QDialog*>(QApplication::activeModalWidget());
                CHECK(dlg && dlg->windowTitle().contains("成就墙"));
                int cards = 0;
                for (auto *w : dlg->findChildren<QWidget*>())
                    if (w->accessibleName().contains("解锁")) ++cards;
                CHECK(cards == 6);
                opened = true;
                dlg->accept();
            });
            btn->click();
        }
        CHECK(opened);
    }
    else if (std::strcmp(argv[1], "progress") == 0) TurnTest::progress(g);
    else if (std::strcmp(argv[1], "victory") == 0) TurnTest::victory(g);
    else if (std::strcmp(argv[1], "retry") == 0) TurnTest::retry(g);
    else if (std::strcmp(argv[1], "transition") == 0) TurnTest::transition(g);
    else return 2;
}
