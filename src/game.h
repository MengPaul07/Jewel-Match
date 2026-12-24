/* 类和状态机定义 */
#pragma once
#include <QWidget>
#include "bitset.h"
#include "stack.h"
#include "queue.h"

class QLabel;
class QPushButton;

class Game : public QWidget
{
public:
    static constexpr int DefaultSize = 8;
    static constexpr int MaxSize = 16;
    static constexpr int MaxStackCapacity = 32;
    static constexpr int MaxQueueCapacity = MaxSize * MaxSize;
    enum Tool { Hammer, Bomb, Cross, Rainbow, NoTool };
    struct Inventory {
        int stock[NoTool];
        int &operator[](int i) { return stock[i]; }
        int operator[](int i) const { return stock[i]; }
        bool operator==(const Inventory &other) const {
            for (int i=0; i<NoTool; ++i)
                if (stock[i] != other.stock[i]) return false;
            return true;
        }
    };
    static constexpr Inventory StarterKit{3, 2, 1, 1};
    static constexpr int Orb = 6;
    using Pins = BitSet<MaxQueueCapacity>;

    explicit Game(QWidget *parent = nullptr);
    Game(int rows, int cols, QWidget *parent = nullptr);

private:
    // 棋盘格子坐标
    struct Cell {
        int row;
        int col;
    };

    struct Stage {
        int id = 0, used = 0, cleared = 0, tools = 0, combo = 0;
        int medals() const {
            if (!won()) return 0;
            return 1 | (used <= 10 ? 2 : 0) | (tools >= 3 ? 4 : 0)
                | (combo >= 3 ? 8 : 0) | (!tools ? 16 : 0) | (id == 10 ? 32 : 0);
        }
        Pins ice;
        int target() const { return 16 + id * 4; }
        bool won() const { return id && ice.none() && cleared >= target(); }
    } stage_;
    int extra_ = 0, rewind_ = 1, bonus_ = -1;
    void finishStage();
    void showVictory(const QString &reward, const QStringList &titles);

    // 游戏状态快照，用于撤销操作。
    struct Snapshot {
        int board[MaxSize][MaxSize];
        qint64 score;
        Inventory inventory;
        Stage stage;
    };

    // 游戏状态机
    enum class State { Ready, Swapping, Resolving, GameOver };

    friend struct TurnTest;
    static constexpr int MaxCascadeRounds = 100;
    static constexpr int PointsPerGem = 10;
    Snapshot snapshot() const;
    void restore(const Snapshot &snapshot);
    void newGame();// 开始新游戏
    void onCellClicked(Cell cell);// 处理格子点击事件
    void trySwap(Cell first, Cell second); // 尝试交换两个格子
    using Marks = bool[MaxSize][MaxSize];
    int countFives(Pins *pins = nullptr, Cell first = {-1, -1}, Cell second = {-1, -1}) const;
    bool markTool(Tool tool, Cell target, Marks &marked) const;
    void useTool(Tool tool, Cell target);
    void resolve(const Snapshot &before, Marks &marked, bool directHit,
        Cell first = {-1, -1}, Cell second = {-1, -1});
    void playFrames(bool replay);
    void undo();// 撤销上一步操作
    void refreshBoard(const Pins &pins = {});// 刷新棋盘显示

    void generateBoard();
    bool hasValidMove();
    bool shuffleBoard();

    // 扫描横纵三连，标记匹配格并返回是否找到匹配。
    bool findMatches(bool (&marked)[MaxSize][MaxSize]) const; // 扫描横纵三连，标记匹配格并返回是否找到匹配
    int removeMatches(const bool (&marked)[MaxSize][MaxSize]); // 移除匹配格并返回消除的宝石数量
    void dropAndFill(const Pins &pins = {}); // 下落时保留本回合生成的彩虹球

    const int rows_;
    const int cols_;
    int board_[MaxSize][MaxSize]{}; // 0 为空格，1～5 为普通宝石，6 为彩虹球
    QPushButton *buttons_[MaxSize][MaxSize]{}; // 棋盘格子按钮
    QLabel *scoreLabel_ = nullptr; // 分数标签
    QPushButton *undoButton_ = nullptr; // 撤销按钮

    State state_ = State::Ready; // 当前游戏状态
    Cell selected_{-1, -1}; // 当前选中的格子
    qint64 score_ = 0; // 当前分数
    Inventory inventory_ = StarterKit;
    Tool armed_ = NoTool;
    Stack<Snapshot, MaxStackCapacity> undoStack_; // 撤销快照栈
};
