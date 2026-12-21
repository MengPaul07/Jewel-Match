#include "game.h"
#include <QRandomGenerator>

namespace {
// 0 留给消除后的空格，普通宝石编号为 1～5。
constexpr int GemTypes = 5;
// 限制整盘重试次数，避免死局或无法重排的盘面让界面一直等待。
constexpr int MaxAttempts = 100;
using Board = int[Game::MaxSize][Game::MaxSize];

// 按行从左到右填盘。新宝石只能和左边两格或上方两格组成新的三连。
// 先检查下标再读取数组，前两列和前两行也可以直接调用。
bool makesTriple(const Board &board, int row, int col, int gem)
{
    if (gem == Game::Orb)
        return false;
    return (col >= 2 && board[row][col - 1] == gem && board[row][col - 2] == gem)
        || (row >= 2 && board[row - 1][col] == gem && board[row - 2][col] == gem);
}
}

// 开局需要同时满足两个条件：盘面没有现成的三连，玩家至少有一步能消除。
void Game::generateBoard()
{
    auto *random = QRandomGenerator::global();
    for (int attempt = 0; attempt < MaxAttempts; ++attempt) {
        for (int row = 0; row < rows_; ++row) {
            for (int col = 0; col < cols_; ++col) {
                // 左方和上方各最多排除一种颜色，五种宝石至少剩三种可选。
                // 因此 count 一定大于 0，可以直接从候选中随机选取。
                int choices[GemTypes];
                int count = 0;
                for (int gem = 1; gem <= GemTypes; ++gem)
                    if (!makesTriple(board_, row, col, gem))
                        choices[count++] = gem;
                board_[row][col] = choices[random->bounded(count)];
            }
        }
        // 局部检查只能保证没有三连。若整盘无解，就重新生成。
        if (hasValidMove())
            return;
    }

    // 兜底盘前两行以 1 2 1 和 2 1 2 开头，交换 (0,1) 和 (1,1) 即可消除。
    for (int row = 0; row < rows_; ++row)
        for (int col = 0; col < cols_; ++col)
            board_[row][col] = 1 + (row + col) % 2;
}

bool Game::hasValidMove()
{
    // 交换只改变两个位置，新产生的三连必定经过其中至少一个位置。
    // 例如第 col 列可以是三连的末格、中间格或首格，对应起点
    // col-2、col-1、col。纵向同理，越过棋盘边界的窗口直接跳过。
    auto matched = [this](int row, int col) {
        const int gem = board_[row][col];
        for (int start = col - 2; start <= col; ++start)
            if (start >= 0 && start + 2 < cols_ && board_[row][start] == gem
                && board_[row][start + 1] == gem && board_[row][start + 2] == gem)
                return true;
        for (int start = row - 2; start <= row; ++start)
            if (start >= 0 && start + 2 < rows_ && board_[start][col] == gem
                && board_[start + 1][col] == gem && board_[start + 2][col] == gem)
                return true;
        return false;
    };
    // 用引用直接试换棋盘上的宝石。先记下结果，再换回去，
    // 保证即使第一步就发现可行交换，调用者看到的仍是原盘。
    auto canSwap = [&](int row, int col, int otherRow, int otherCol) {
        int &a = board_[row][col];
        int &b = board_[otherRow][otherCol];
        if (!a || !b || a == b)
            return false;
        if (a == Orb || b == Orb)
            return true;
        qSwap(a, b);
        const bool valid = matched(row, col) || matched(otherRow, otherCol);
        qSwap(a, b);
        return valid;
    };

    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            // 每对相邻格只试一次。向左和向上的交换已由之前的格子检查过。
            if (col + 1 < cols_ && canSwap(row, col, row, col + 1))
                return true;
            if (row + 1 < rows_ && canSwap(row, col, row + 1, col))
                return true;
        }
    }
    return false;
}

bool Game::shuffleBoard()
{
    // 逐格从剩余宝石中随机选取，保留各种宝石的数量。
    int gems[MaxQueueCapacity];
    int total = 0;
    Board original{};
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            // 洗牌在下落补齐后执行，遇到空格就保留原盘并返回失败。
            if (board_[row][col] == 0)
                return false;
            gems[total++] = board_[row][col];
            original[row][col] = board_[row][col];
        }
    }

    auto *random = QRandomGenerator::global();

    for (int attempt = 0; attempt < MaxAttempts; ++attempt) {
        // gems 的前 remaining 个元素还未使用，后面是已经放好的宝石。
        // 每次只交换数组元素，重试时恢复 remaining 就能重新使用全部宝石。
        int remaining = total;
        while (remaining > 0) {
            // 已放数量就是下一个格子的一维下标，除以列数得到行，取余得到列。
            const int row = (total - remaining) / cols_;
            const int col = (total - remaining) % cols_;
            // 随机选起点，再循环找一个不会形成三连的候选。
            // 全部试过仍无合适宝石，说明这次排列走进了死胡同，需要重排。
            int index = random->bounded(remaining);
            int tried = 0;
            while (tried < remaining && makesTriple(board_, row, col, gems[index])) {
                index = (index + 1) % remaining;
                ++tried;
            }
            if (tried == remaining)
                break;
            board_[row][col] = gems[index];
            // 将选中的宝石换到未使用区的末尾，缩小范围即可移除它。
            --remaining;
            qSwap(gems[index], gems[remaining]);
        }
        // 只有填满后才能检查可行交换，未填区域可能还留着上次尝试的值。
        if (remaining == 0 && hasValidMove())
            return true;
    }

    // 无法排出可玩盘时还原，交给回合层处理。
    for (int row = 0; row < rows_; ++row)
        for (int col = 0; col < cols_; ++col)
            board_[row][col] = original[row][col];
    return false;
}

bool Game::findMatches(bool (&marked)[MaxSize][MaxSize]) const
{
    // 级联的每轮检测都从空标记开始，避免上轮坐标误伤新补入的宝石。
    for (auto &row : marked)
        for (bool &cell : row)
            cell = false;

    // 例如四连 AAAA，前 3 格和后 3 格分别命中，合起来正好覆盖 4 格。
    // 扫描时只做标记，等横纵两个方向都检查完再消除，避免漏掉交叉匹配。
    bool found = false;
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            const int gem = board_[row][col];
            // 连续的空格不参与匹配。
            if (gem == 0 || gem == Orb)
                continue;
            if (col >= 2 && board_[row][col - 1] == gem && board_[row][col - 2] == gem) {
                marked[row][col] = marked[row][col - 1] = marked[row][col - 2] = true;
                found = true;
            }
            if (row >= 2 && board_[row - 1][col] == gem && board_[row - 2][col] == gem) {
                marked[row][col] = marked[row - 1][col] = marked[row - 2][col] = true;
                found = true;
            }
        }
    }
    return found;
}

int Game::removeMatches(const bool (&marked)[MaxSize][MaxSize])
{
    // 每个坐标只访问一次。十字交点即使被横纵两次标记，也只入队一次。
    // 队列容量等于最大棋盘格数，整盘同时消除也能容纳。
    Queue<Cell, MaxQueueCapacity> pending;
    for (int row = 0; row < rows_; ++row)
        for (int col = 0; col < cols_; ++col)
            if (marked[row][col] && board_[row][col] != 0)
                pending.enqueue({row, col});

    // 出队会改变队列长度，提前保存实际消除数，供回合层计算得分。
    const int removed = pending.size();
    Cell cell;
    while (pending.dequeue(cell))
        board_[cell.row][cell.col] = 0;
    return removed;
}

#ifdef JEWEL_GAMEPLAY_TEST
// 仅 GameplayTest 观察下落前的空位和分数，并提供可复现的补充序列。
void gameplayBeforeDrop(const Game &g);
int gameplayRefill(int types);
#endif

void Game::dropAndFill(const Pins &pins)
{
#ifdef JEWEL_GAMEPLAY_TEST
    gameplayBeforeDrop(*this);
#endif
    for (int col = 0; col < cols_; ++col) {
        // row 从下往上读，dest 指向下一个写入位置。遇到空格只移动 row，
        // 所以宝石只会原地保留或向下移动，不会覆盖尚未读取的宝石。
        int dest = rows_ - 1;
        auto fixed = [&](int row) { return pins[row * cols_ + col]; };
        for (int row = rows_ - 1; row >= 0; --row) {
            if (fixed(row) || !board_[row][col])
                continue;
            while (dest >= 0 && fixed(dest))
                --dest;
            board_[dest--][col] = board_[row][col];
        }
        // 只补普通宝石。旧球参与下落，本回合新生成的球保留落点。
        for (; dest >= 0; --dest)
            if (!fixed(dest))
#ifdef JEWEL_GAMEPLAY_TEST
                board_[dest][col] = gameplayRefill(GemTypes);
#else
                board_[dest][col] = QRandomGenerator::global()->bounded(1, GemTypes + 1);
#endif
    }
}
