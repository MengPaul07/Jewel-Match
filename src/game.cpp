/*主体逻辑*/

#include "game.h"
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

Game::Game(QWidget *parent)
    : Game(DefaultSize, DefaultSize, parent) {}

Game::Game(int rows, int cols, QWidget *parent)
    : QWidget(parent),
      rows_(qBound(3, rows, MaxSize)),
      cols_(qBound(3, cols, MaxSize))
{
    auto *layout = new QVBoxLayout(this);
    scoreLabel_ = new QLabel(this);
    layout->addWidget(scoreLabel_);

    // 创建棋盘格子按钮
    auto *grid = new QGridLayout;
    layout->addLayout(grid);
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            auto *button = new QPushButton(this);
            button->setMinimumSize(36, 36);
            button->setCheckable(true);
            buttons_[row][col] = button;
            grid->addWidget(button, row, col);
            connect(button, &QPushButton::clicked, this, [this, row, col] {
                onCellClicked({row, col});
            });
        }
    }

    // 创建控制按钮
    auto *restart = new QPushButton(tr("Restart"), this);
    undoButton_ = new QPushButton(tr("Undo"), this);
    layout->addWidget(restart);
    layout->addWidget(undoButton_);
    connect(restart, &QPushButton::clicked, this, &Game::newGame);
    connect(undoButton_, &QPushButton::clicked, this, &Game::undo);
    newGame();
}

// 开始新游戏
void Game::newGame()
{
    if (state_ == State::Swapping || state_ == State::Resolving)
        return;

    score_ = 0;
    selected_ = {-1, -1};
    undoStack_.clear();
    state_ = State::Ready;
    for (int row = 0; row < rows_; ++row)
        for (int col = 0; col < cols_; ++col)
            board_[row][col] = 0;

    // TODO: 生成无初始匹配且有可行交换的棋盘。
    refreshBoard();
}

// 处理格子点击事件
void Game::onCellClicked(Cell cell)
{
    if (state_ != State::Ready)
        return;

    const int rowDistance = qAbs(selected_.row - cell.row);
    const int colDistance = qAbs(selected_.col - cell.col);
    if (selected_.row >= 0 && rowDistance + colDistance == 1) {
        const Cell first = selected_;
        selected_ = {-1, -1};
        trySwap(first, cell);
    } else if (rowDistance == 0 && colDistance == 0) {
        selected_ = {-1, -1};
    } else {
        selected_ = cell;
    }
    refreshBoard();
}

// 尝试交换两个格子
void Game::trySwap(Cell first, Cell second)
{
    // TODO: 校验交换、保存快照并推进消除与级联。
    Q_UNUSED(first);
    Q_UNUSED(second);
}


// 撤销上一步操作
void Game::undo()
{
    Snapshot snapshot{};
    if (state_ != State::Ready || !undoStack_.pop(snapshot))
        return;

    for (int row = 0; row < rows_; ++row)
        for (int col = 0; col < cols_; ++col)
            board_[row][col] = snapshot.board[row][col];
    score_ = snapshot.score;
    selected_ = {-1, -1};
    refreshBoard();
}

// 刷新棋盘显示
void Game::refreshBoard()
{
    scoreLabel_->setText(tr("Score: %1").arg(score_));
    undoButton_->setEnabled(state_ == State::Ready && !undoStack_.empty());
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            auto *button = buttons_[row][col];
            const int gem = board_[row][col];
            button->setText(gem == 0 ? QStringLiteral("·") : QString::number(gem));
            button->setChecked(row == selected_.row && col == selected_.col);
            button->setEnabled(state_ == State::Ready);
        }
    }
}


bool Game::findMatches(bool (&marked)[MaxSize][MaxSize]) const
{
    // TODO: 扫描横纵三连，标记匹配格并返回是否找到匹配。
    // 建议用queue.h实现的bfs写这个函数
    for (auto &row : marked)
        for (bool &cell : row)
            cell = false;
    return false;
}

int Game::removeMatches(const bool (&marked)[MaxSize][MaxSize])
{
    //TODO: 移除标记的匹配格，返回消除的格子数。
    Q_UNUSED(marked);
    return 0;
}

void Game::dropAndFill()
{
    // TODO: 下落并填充新格子。
}



