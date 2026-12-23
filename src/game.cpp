#include "game.h"

// 结算期间拒绝重开，其他状态下清空历史并重新生成棋盘。
void Game::newGame()
{
    if (state_ == State::Swapping || state_ == State::Resolving)
        return;

    stage_ = Stage{stage_.id};
    extra_ = 0;
    rewind_ = 1;
    if (stage_.id) {
        // 交错分布，冰层固定在格子上，消除该格的宝石才能破冰。
        for (int i = 0; i < stage_.id + 1; ++i)
            stage_.ice.set((stage_.id * 7 + i * 19) % (rows_ * cols_));
    }
    score_ = 0;
    inventory_ = StarterKit;
    if (stage_.id && bonus_ >= 0) {
        if (bonus_ < NoTool) ++inventory_[bonus_];
        else if (bonus_ == NoTool) extra_ = 3;
        else ++rewind_;
    }
    armed_ = NoTool;
    selected_ = {-1, -1};
    undoStack_.clear();
    state_ = State::Ready;
    for (int row = 0; row < rows_; ++row)
        for (int col = 0; col < cols_; ++col)
            board_[row][col] = 0;

    generateBoard();
    refreshBoard();
}

// 原生二维数组逐格复制，保留本次操作前的棋盘和累计分。
Game::Snapshot Game::snapshot() const
{
    Snapshot saved{};
    saved.score = score_;
    saved.stage = stage_;
    saved.inventory = inventory_;
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            saved.board[r][c] = board_[r][c];
    return saved;
}

// 先检查边界，再以曼哈顿距离判断正交相邻，避免非法下标访问。
void Game::trySwap(Cell first, Cell second)
{
    auto inside = [this](Cell c) {
        return c.row >= 0 && c.row < rows_ && c.col >= 0 && c.col < cols_;
    };
    if (state_ != State::Ready || !inside(first) || !inside(second))
        return;
    if (qAbs(first.row - second.row) + qAbs(first.col - second.col) != 1)
        return;
    int &a = board_[first.row][first.col];
    int &b = board_[second.row][second.col];
    if (a < 1 || a > Orb || b < 1 || b > Orb || a == b)
        return;

    state_ = State::Swapping;
    const Snapshot before = snapshot();

    qSwap(a, b);
    bool marked[MaxSize][MaxSize]{};
    // 先交换，再标记该球和所选颜色。其他彩虹球不参与这次清除。
    if (a == Orb || b == Orb) {
        const int color = a == Orb ? b : a;
        const Cell orb = a == Orb ? first : second;
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c)
                marked[r][c] = board_[r][c] == color;
        marked[orb.row][orb.col] = true;
        resolve(before, marked, true);
        return;
    }
    // 新形成的匹配必须经过至少一个交换点。
    if (!findMatches(marked) ||
        !(marked[first.row][first.col] || marked[second.row][second.col])) {
        qSwap(a, b);
        state_ = State::Ready;
        return;
    }

    resolve(before, marked, false, first, second);
}

// 按完整连续段计数。试换提示只读棋盘，真正结算时才记录新球落点。
int Game::countFives(Pins *pins, Cell first, Cell second) const
{
    int awards = 0;
    auto scan = [&](int row, int col, int dy, int dx, int length) {
        auto gem = [&](int k) { return board_[row + k*dy][col + k*dx]; };
        for (int start = 0, end = 0; start < length; start = end) {
            end = start + 1;
            while (end < length && gem(end) == gem(start))
                ++end;
            if (end - start < 5 || !gem(start) || gem(start) == Orb)
                continue;
            ++awards;
            if (!pins)
                continue;
            // 两个交换点都检查，反向拖动也能落在实际构成五连的那一格。
            auto place = [&](int k) {
                if (k < start || k >= end)
                    return false;
                const int index = (row + k*dy) * cols_ + col + k*dx;
                if (pins->test(index))
                    return false;
                pins->set(index);
                return true;
            };
            auto atSwap = [&](Cell cell) {
                return dx ? cell.row == row && place(cell.col) : cell.col == col && place(cell.row);
            };
            if (atSwap(second) || atSwap(first))
                continue;
            // 自然连消取中点。若两条五连相交，共用点已占用时向两侧寻找。
            const int mid = (start + end - 1) / 2;
            for (int d = 0; d < end - start; ++d)
                if (place(mid + d) || place(mid - d))
                    break;
        }
    };
    for (int r = 0; r < rows_; ++r)
        scan(r, 0, 0, 1, cols_);
    for (int c = 0; c < cols_; ++c)
        scan(0, c, 1, 0, rows_);
    return awards;
}

// 预览和实际消除共用范围判断，棋盘边缘的作用范围自然截断。
bool Game::markTool(Tool tool, Cell target, Marks &marked) const
{
    const int y = target.row, x = target.col;
    if (tool < Hammer || tool >= NoTool || y < 0 || y >= rows_ || x < 0 || x >= cols_
        || !board_[y][x] || inventory_[tool] <= 0 || (tool == Rainbow && board_[y][x] == Orb))
        return false;
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            switch (tool) {
            case Rainbow:
            case Hammer: marked[r][c] = r == y && c == x; break;
            case Bomb: marked[r][c] = qAbs(r - y) <= 1 && qAbs(c - x) <= 1; break;
            case Cross: marked[r][c] = r == y || c == x; break;
            default: return false;
            }
        }
    }
    return true;
}

void Game::useTool(Tool tool, Cell target)
{
    Marks marked{};
    if (state_ != State::Ready || !markTool(tool, target, marked))
        return;
    const Snapshot before = snapshot();
    --inventory_[tool];
    if (stage_.id) ++stage_.tools;
    armed_ = NoTool;
    if (tool == Rainbow) {
        board_[target.row][target.col] = Orb;
        selected_ = {-1, -1};
        if (stage_.id) ++stage_.used;
        undoStack_.pushRecent(before);
        return;
    }
    resolve(before, marked, true);
}

void Game::resolve(const Snapshot &before, Marks &marked, bool directHit, Cell first, Cell second)
{
    state_ = State::Resolving;
    Pins pins;
    // 首轮倍率为 1。第 100 轮仍可正常得分，若还有匹配则整步回滚。
    int round = 0;
    do {
        if (++round > MaxCascadeRounds) {
            restore(before);
            return;
        }
        if (!directHit) {
            if (round == 1)
                countFives(&pins, first, second);
            else
                countFives(&pins);
        }
        if (stage_.id) {
            for (int i = 0; i < rows_ * cols_; ++i)
                if (marked[i / cols_][i % cols_]) stage_.ice.reset(i);
        }
        const int count = removeMatches(marked);
        if (stage_.id) stage_.cleared += count;
        if (count < (directHit ? 1 : 3) || count > rows_ * cols_) {
            restore(before);
            return;
        }
        score_ += qint64(PointsPerGem) * count * round;
        directHit = false;
        // 五颗照常计分，在清空的落点生成新球，固定至本回合的连消结束。
        if (pins.any())
            for (int i = 0; i < rows_ * cols_; ++i)
                if (pins[i])
                    board_[i / cols_][i % cols_] = Orb;
        if (isVisible()) refreshBoard(pins);
        dropAndFill(pins);
        if (isVisible()) refreshBoard(pins);
    } while (findMatches(marked));

    if (stage_.id) stage_.combo = qMax(stage_.combo, round);
    // 洗牌属于当前回合。等棋盘稳定可玩后才入栈，失败不会挤掉旧记录。
    if (!hasValidMove() && !shuffleBoard()) {
        restore(before);
        return;
    }
    if (stage_.id) ++stage_.used;
    undoStack_.pushRecent(before);
    selected_ = {-1, -1};
    state_ = State::Ready;
}

// 每次只弹出一份完整回合快照。
void Game::undo()
{
    Snapshot snapshot{};
    if (state_ == State::Ready && (!stage_.id || rewind_) && undoStack_.pop(snapshot)) {
        if (stage_.id) --rewind_;
        restore(snapshot);
    }
}

// 逐格复原，同时解除结算锁。
void Game::restore(const Snapshot &snapshot)
{
    state_ = State::Ready;
    for (int row = 0; row < rows_; ++row)
        for (int col = 0; col < cols_; ++col)
            board_[row][col] = snapshot.board[row][col];
    score_ = snapshot.score;
    stage_ = snapshot.stage;
    inventory_ = snapshot.inventory;
    armed_ = NoTool;
    selected_ = {-1, -1};
    refreshBoard();
}
