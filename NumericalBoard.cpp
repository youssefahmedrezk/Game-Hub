#include "NumericalBoard.h"
using namespace std;
using namespace bgf;

NumericalBoard::NumericalBoard()
    : Board<int>(3, 3, BLANK)
{
    for (int i = 0; i < 10; ++i) {
        used[i] = false;
    }
}

bool NumericalBoard::update_board(const Move<int>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    int sym = move.get_symbol();

    if (sym <=0|| sym > 9)
        return false;

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != BLANK)
        return false;

    if (used[sym])
        return false;

    if ((n_moves % 2 == 0) != (sym % 2 == 1))  // even moves = odd turn
        return false;

    board[x][y] = sym;
    used[sym] = true;
    ++n_moves;

    return true;
}

bool NumericalBoard::undo_move(const Move<int>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    int num = board[x][y];

    board[x][y] = BLANK;
    used[num] = false;
    --n_moves;

    return true;
}

bool NumericalBoard::is_win(const Player<int>& player) const
{

    if (n_moves == 0 || (player.get_symbol() % 2 == 1) != (n_moves % 2 == 1))
        return false;

    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] != BLANK && board[i][1] != BLANK && board[i][2] != BLANK && board[i][0] + board[i][1] + board[i][2] == 15) ||
            (board[0][i] != BLANK && board[1][i] != BLANK && board[2][i] != BLANK && board[0][i] + board[1][i] + board[2][i] == 15))
        {
            return true;
        }
    }

    if (board[0][0] != BLANK && board[1][1] != BLANK && board[2][2] != BLANK && board[0][0] + board[1][1] + board[2][2] == 15)
        return true;

    if (board[0][2] != BLANK && board[1][1] != BLANK && board[2][0] != BLANK && board[0][2] + board[1][1] + board[2][0] == 15)
        return true;

    return false;
}

bool NumericalBoard::is_draw(const Player<int>& player) const
{
    return n_moves == 9 && !is_win(player);
}

unique_ptr<Board<int>> NumericalBoard::clone() const
{
    return make_unique<NumericalBoard>(*this);
}

vector<Move<int>> NumericalBoard::get_valid_moves(int symbol) const
{
    vector<Move<int>> moves;

    for (int num = 1; num <= 9; ++num)
    {
        if (used[num] || (num % 2) != (symbol % 2))
            continue;

        for (int i = 0; i < rows; ++i)
        {
            for (int j = 0; j < columns; ++j)
            {
                if (board[i][j] == BLANK)
                {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }

    return moves;
}