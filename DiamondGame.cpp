#include "DiamondGame.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
    const int DX[4] = { 0, 1, 1, 1 };
    const int DY[4] = { 1, 0, 1, -1 };
}

DiamondBoard::DiamondBoard() : bgf::Board<char>(SIZE, SIZE, BLANK)
{
    for (int i = 0; i < SIZE; ++i)
    {
        for (int j = 0; j < SIZE; ++j)
        {
            if (!is_playable(i, j))
            {
                board[i][j] = INVALID;
            }
        }
    }
}

bool DiamondBoard::is_playable(int x, int y)
{
    return x >= 0 && x < SIZE && y >= 0 && y < SIZE &&
           std::abs(x - 3) + std::abs(y - 3) <= 3;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !is_playable(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !is_playable(x, y) || board[x][y] == BLANK)
    {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::has_win(char s) const
{
    struct Segment
    {
        int dir;
        int cx[4];
        int cy[4];
        int len;
    };
    std::vector<Segment> threes, fours;

    for (int x = 0; x < SIZE; ++x)
    {
        for (int y = 0; y < SIZE; ++y)
        {
            for (int d = 0; d < 4; ++d)
            {
                for (int len = 3; len <= 4; ++len)
                {
                    Segment seg{ d, {}, {}, len };
                    bool ok = true;
                    for (int k = 0; k < len && ok; ++k)
                    {
                        int cx = x + DX[d] * k;
                        int cy = y + DY[d] * k;
                        if (!in_bounds(cx, cy) || board[cx][cy] != s)
                        {
                            ok = false;
                        }
                        seg.cx[k] = cx;
                        seg.cy[k] = cy;
                    }
                    if (ok)
                    {
                        (len == 3 ? threes : fours).push_back(seg);
                    }
                }
            }
        }
    }

    for (const auto& a : threes)
    {
        for (const auto& b : fours)
        {
            if (a.dir == b.dir)
            {
                continue;
            }
            int shared = 0;
            for (int i = 0; i < 3; ++i)
            {
                for (int j = 0; j < 4; ++j)
                {
                    if (a.cx[i] == b.cx[j] && a.cy[i] == b.cy[j])
                    {
                        ++shared;
                    }
                }
            }
            if (shared <= 1)
            {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const
{
    return has_win(player.get_symbol());
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == CELLS && !has_win('X') && !has_win('O');
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const
{
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve(CELLS - n_moves);
    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

DiamondPlayer::DiamondPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char DiamondPlayer::opponent_symbol() const
{
    return (symbol == 'X') ? 'O' : 'X';
}

int DiamondPlayer::evaluate(const bgf::Board<char>& b) const
{
    const auto& m = b.get_board_matrix();
    char opp = opponent_symbol();
    int score = 0;

    for (int x = 0; x < b.get_rows(); ++x)
    {
        for (int y = 0; y < b.get_columns(); ++y)
        {
            for (int d = 0; d < 4; ++d)
            {
                for (int len = 3; len <= 4; ++len)
                {
                    int mine = 0, theirs = 0;
                    bool ok = true;
                    for (int k = 0; k < len && ok; ++k)
                    {
                        int cx = x + DX[d] * k;
                        int cy = y + DY[d] * k;
                        if (!DiamondBoard::is_playable(cx, cy))
                        {
                            ok = false;
                            break;
                        }
                        if (m[cx][cy] == symbol)
                        {
                            ++mine;
                        }
                        else if (m[cx][cy] == opp)
                        {
                            ++theirs;
                        }
                    }
                    if (!ok)
                    {
                        continue;
                    }
                    if (theirs == 0)
                    {
                        score += mine * mine;
                    }
                    if (mine == 0)
                    {
                        score -= theirs * theirs;
                    }
                }
            }
        }
    }
    return score;
}

int DiamondPlayer::search(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const
{
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe))
    {
        return 1000 - depth;
    }
    if (sim_board.is_win(opp_probe))
    {
        return depth - 1000;
    }
    if (sim_board.is_draw(self_probe))
    {
        return 0;
    }
    if (depth >= MAX_DEPTH)
    {
        return evaluate(sim_board);
    }

    if (is_maximizing)
    {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(symbol))
        {
            sim_board.update_board(move);
            best = std::max(best, search(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha)
            {
                break;
            }
        }
        return best;
    }

    int best = std::numeric_limits<int>::max();
    for (const auto& move : sim_board.get_valid_moves(opponent_symbol()))
    {
        sim_board.update_board(move);
        best = std::min(best, search(sim_board, depth + 1, alpha, beta, true));
        sim_board.undo_move(move);
        beta = std::min(beta, best);
        if (beta <= alpha)
        {
            break;
        }
    }
    return best;
}

std::optional<bgf::Move<char>> DiamondPlayer::choose_move()
{
    const bgf::Board<char>* real = get_board_ptr();
    if (!real)
    {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> sim_board = real->clone();
    if (!sim_board)
    {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty())
    {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : candidates)
    {
        sim_board->update_board(move);
        int score = search(*sim_board, 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players()
{
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM)
        {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        if (type == bgf::PlayerType::AI)
        {
            return std::make_shared<DiamondPlayer>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };
    return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    std::cout << "\n"
              << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 6, inside the diamond): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 6: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const
{
    int n = static_cast<int>(matrix.size());
    std::cout << "\n    ";
    for (int j = 0; j < n; ++j)
    {
        std::cout << "  " << j << "  ";
    }
    std::cout << "\n";

    for (int i = 0; i < n; ++i)
    {
        std::cout << "  " << i << " ";
        for (int j = 0; j < n; ++j)
        {
            if (!DiamondBoard::is_playable(i, j))
            {
                std::cout << "    ";
            }
            else
            {
                std::cout << "[ " << matrix[i][j] << " ]";
            }
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}
