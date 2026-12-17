#include "SmartAI.h"
#include <algorithm>
#include <limits>

SafeRandomCharPlayer::SafeRandomCharPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::RANDOM),
      rng(std::random_device{}())
{
}

std::optional<bgf::Move<char>> SafeRandomCharPlayer::choose_move()
{
    const bgf::Board<char>* board = get_board_ptr();
    if (!board)
    {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> moves = board->get_valid_moves(symbol);
    if (moves.empty())
    {
        const auto& mat = board->get_board_matrix();
        int rows = board->get_rows();
        int cols = board->get_columns();
        for (int r = 0; r < rows; ++r)
        {
            for (int c = 0; c < cols; ++c)
            {
                if (mat[r][c] == ' ')
                {
                    moves.emplace_back(r, c, symbol);
                }
            }
        }
    }

    if (moves.empty())
    {
        return std::nullopt;
    }

    std::uniform_int_distribution<int> dist(0, static_cast<int>(moves.size()) - 1);
    return moves[dist(rng)];
}

InfinityMinimaxPlayer::InfinityMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char InfinityMinimaxPlayer::opponent_symbol() const
{
    return (symbol == 'X') ? 'O' : 'X';
}

int InfinityMinimaxPlayer::evaluate(const bgf::Board<char>& b) const
{
    const auto& m = b.get_board_matrix();
    char opp = opponent_symbol();
    int score = 0;

    if (m[1][1] == symbol)
    {
        score += 3;
    }
    else if (m[1][1] == opp)
    {
        score -= 3;
    }

    int lines[8][3][2] = {
        {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
        {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
        {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
    };

    for (int i = 0; i < 8; ++i)
    {
        int mine = 0;
        int theirs = 0;
        for (int k = 0; k < 3; ++k)
        {
            char c = m[lines[i][k][0]][lines[i][k][1]];
            if (c == symbol)
            {
                ++mine;
            }
            else if (c == opp)
            {
                ++theirs;
            }
        }
        if (mine == 2 && theirs == 0)
        {
            score += 5;
        }
        else if (theirs == 2 && mine == 0)
        {
            score -= 5;
        }
    }
    return score;
}

int InfinityMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const
{
    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("Opp", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(me))
    {
        return 100 - depth;
    }
    if (sim_board.is_win(opp))
    {
        return depth - 100;
    }
    if (depth >= 5)
    {
        return evaluate(sim_board);
    }

    if (is_maximizing)
    {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(symbol))
        {
            auto next = sim_board.clone();
            if (!next || !next->update_board(move))
            {
                continue;
            }
            best = std::max(best, minimax(*next, depth + 1, alpha, beta, false));
            alpha = std::max(alpha, best);
            if (beta <= alpha)
            {
                break;
            }
        }
        return best;
    }
    else
    {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol()))
        {
            auto next = sim_board.clone();
            if (!next || !next->update_board(move))
            {
                continue;
            }
            best = std::min(best, minimax(*next, depth + 1, alpha, beta, true));
            beta = std::min(beta, best);
            if (beta <= alpha)
            {
                break;
            }
        }
        return best;
    }
}

std::optional<bgf::Move<char>> InfinityMinimaxPlayer::choose_move()
{
    const bgf::Board<char>* real = get_board_ptr();
    if (!real)
    {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidates = real->get_valid_moves(symbol);
    if (candidates.empty())
    {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates[0];

    for (const auto& move : candidates)
    {
        auto sim = real->clone();
        if (!sim || !sim->update_board(move))
        {
            continue;
        }
        int score = minimax(*sim, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

MemoryMinimaxPlayer::MemoryMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
      known_board(3, std::vector<char>(3, ' '))
{
}

char MemoryMinimaxPlayer::opponent_symbol() const
{
    return (symbol == 'X') ? 'O' : 'X';
}

bool MemoryMinimaxPlayer::check_win_matrix(const std::vector<std::vector<char>>& b, char s) const
{
    for (int i = 0; i < 3; ++i)
    {
        if ((b[i][0] == s && b[i][1] == s && b[i][2] == s) ||
            (b[0][i] == s && b[1][i] == s && b[2][i] == s))
        {
            return true;
        }
    }
    return (b[0][0] == s && b[1][1] == s && b[2][2] == s) ||
           (b[0][2] == s && b[1][1] == s && b[2][0] == s);
}

int MemoryMinimaxPlayer::minimax(std::vector<std::vector<char>>& b, int moves_count, int depth, int alpha, int beta, bool is_maximizing) const
{
    if (check_win_matrix(b, symbol))
    {
        return 10 - depth;
    }
    if (check_win_matrix(b, opponent_symbol()))
    {
        return depth - 10;
    }
    if (moves_count >= 9)
    {
        return 0;
    }

    if (is_maximizing)
    {
        int best = std::numeric_limits<int>::min();
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                if (b[i][j] == ' ')
                {
                    b[i][j] = symbol;
                    best = std::max(best, minimax(b, moves_count + 1, depth + 1, alpha, beta, false));
                    b[i][j] = ' ';
                    alpha = std::max(alpha, best);
                    if (beta <= alpha)
                    {
                        return best;
                    }
                }
            }
        }
        return best;
    }
    else
    {
        int best = std::numeric_limits<int>::max();
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                if (b[i][j] == ' ')
                {
                    b[i][j] = opponent_symbol();
                    best = std::min(best, minimax(b, moves_count + 1, depth + 1, alpha, beta, true));
                    b[i][j] = ' ';
                    beta = std::min(beta, best);
                    if (beta <= alpha)
                    {
                        return best;
                    }
                }
            }
        }
        return best;
    }
}

std::optional<bgf::Move<char>> MemoryMinimaxPlayer::choose_move()
{
    const bgf::Board<char>* real = get_board_ptr();
    if (!real)
    {
        return std::nullopt;
    }

    if (real->get_n_moves() <= 1)
    {
        known_board = std::vector<std::vector<char>>(3, std::vector<char>(3, ' '));
    }

    const auto& actual = real->get_board_matrix();
    int total_placed = 0;
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            if (actual[i][j] != ' ' && known_board[i][j] == ' ')
            {
                known_board[i][j] = actual[i][j];
            }
            if (actual[i][j] != ' ')
            {
                ++total_placed;
            }
        }
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            if (actual[i][j] == ' ')
            {
                if (!best_move)
                {
                    best_move = bgf::Move<char>(i, j, symbol);
                }
                known_board[i][j] = symbol;
                int score = minimax(known_board, total_placed + 1, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
                known_board[i][j] = ' ';

                if (score > best_score)
                {
                    best_score = score;
                    best_move = bgf::Move<char>(i, j, symbol);
                }
            }
        }
    }

    if (best_move)
    {
        known_board[best_move->get_x()][best_move->get_y()] = symbol;
    }
    return best_move;
}

NumericalMinimaxPlayer::NumericalMinimaxPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

int NumericalMinimaxPlayer::evaluate(const bgf::Board<int>& b) const
{
    const auto& m = b.get_board_matrix();
    int score = 0;

    if (m[1][1] == 5 && (symbol % 2 == 1))
    {
        score += 4;
    }

    int lines[8][3][2] = {
        {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
        {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
        {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
    };

    for (int i = 0; i < 8; ++i)
    {
        int sum = 0;
        int filled = 0;
        for (int k = 0; k < 3; ++k)
        {
            int val = m[lines[i][k][0]][lines[i][k][1]];
            if (val != 0)
            {
                sum += val;
                ++filled;
            }
        }
        if (filled == 2 && sum < 15)
        {
            int needed = 15 - sum;
            if (needed >= 1 && needed <= 9)
            {
                bool my_parity = (needed % 2) == (symbol % 2);
                score += my_parity ? 3 : -3;
            }
        }
    }
    return score;
}

int NumericalMinimaxPlayer::minimax(bgf::Board<int>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const
{
    int opp_sym = (symbol == 1) ? 2 : 1;
    bgf::Player<int> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<int> opp("Opp", opp_sym, bgf::PlayerType::HUMAN);

    if (sim_board.is_win(me))
    {
        return 100 - depth;
    }
    if (sim_board.is_win(opp))
    {
        return depth - 100;
    }
    if (sim_board.get_n_moves() >= 9)
    {
        return 0;
    }
    if (depth >= 4)
    {
        return evaluate(sim_board);
    }

    int turn_sym = is_maximizing ? symbol : opp_sym;
    auto moves = sim_board.get_valid_moves(turn_sym);
    if (moves.empty())
    {
        return 0;
    }

    if (is_maximizing)
    {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves)
        {
            sim_board.update_board(m);
            best = std::max(best, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha)
            {
                break;
            }
        }
        return best;
    }
    else
    {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves)
        {
            sim_board.update_board(m);
            best = std::min(best, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(m);
            beta = std::min(beta, best);
            if (beta <= alpha)
            {
                break;
            }
        }
        return best;
    }
}

std::optional<bgf::Move<int>> NumericalMinimaxPlayer::choose_move()
{
    const bgf::Board<int>* real = get_board_ptr();
    if (!real)
    {
        return std::nullopt;
    }

    auto sim = real->clone();
    if (!sim)
    {
        return std::nullopt;
    }

    auto moves = sim->get_valid_moves(symbol);
    if (moves.empty())
    {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<int>> best_move = moves[0];

    for (const auto& m : moves)
    {
        sim->update_board(m);
        int score = minimax(*sim, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim->undo_move(m);

        if (score > best_score)
        {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

SafeFourByFourAIPlayer::SafeFourByFourAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char SafeFourByFourAIPlayer::opponent_symbol() const
{
    return (symbol == 'X') ? 'O' : 'X';
}

bool SafeFourByFourAIPlayer::check_win(const std::vector<std::vector<char>>& b, char s) const
{
    for (int r = 0; r < 4; ++r)
    {
        for (int c = 0; c <= 1; ++c)
        {
            if (b[r][c] == s && b[r][c + 1] == s && b[r][c + 2] == s)
            {
                return true;
            }
        }
    }
    for (int c = 0; c < 4; ++c)
    {
        for (int r = 0; r <= 1; ++r)
        {
            if (b[r][c] == s && b[r + 1][c] == s && b[r + 2][c] == s)
            {
                return true;
            }
        }
    }
    for (int r = 0; r <= 1; ++r)
    {
        for (int c = 0; c <= 1; ++c)
        {
            if (b[r][c] == s && b[r + 1][c + 1] == s && b[r + 2][c + 2] == s)
            {
                return true;
            }
        }
    }
    for (int r = 0; r <= 1; ++r)
    {
        for (int c = 2; c < 4; ++c)
        {
            if (b[r][c] == s && b[r + 1][c - 1] == s && b[r + 2][c - 2] == s)
            {
                return true;
            }
        }
    }
    return false;
}

int SafeFourByFourAIPlayer::minimax(std::vector<std::vector<char>>& b, int depth, int alpha, int beta, bool is_maximizing) const
{
    if (check_win(b, symbol))
    {
        return 100 + depth;
    }
    if (check_win(b, opponent_symbol()))
    {
        return -100 - depth;
    }
    if (depth <= 0)
    {
        return 0;
    }

    char cur = is_maximizing ? symbol : opponent_symbol();
    int dr[4] = { -1, 1, 0, 0 };
    int dc[4] = { 0, 0, -1, 1 };

    if (is_maximizing)
    {
        int best = std::numeric_limits<int>::min();
        for (int r = 0; r < 4; ++r)
        {
            for (int c = 0; c < 4; ++c)
            {
                if (b[r][c] == cur)
                {
                    for (int d = 0; d < 4; ++d)
                    {
                        int nr = r + dr[d];
                        int nc = c + dc[d];
                        if (nr >= 0 && nr < 4 && nc >= 0 && nc < 4 && b[nr][nc] == ' ')
                        {
                            b[r][c] = ' ';
                            b[nr][nc] = cur;
                            best = std::max(best, minimax(b, depth - 1, alpha, beta, false));
                            b[nr][nc] = ' ';
                            b[r][c] = cur;
                            alpha = std::max(alpha, best);
                            if (beta <= alpha)
                            {
                                return best;
                            }
                        }
                    }
                }
            }
        }
        return (best == std::numeric_limits<int>::min()) ? 0 : best;
    }
    else
    {
        int best = std::numeric_limits<int>::max();
        for (int r = 0; r < 4; ++r)
        {
            for (int c = 0; c < 4; ++c)
            {
                if (b[r][c] == cur)
                {
                    for (int d = 0; d < 4; ++d)
                    {
                        int nr = r + dr[d];
                        int nc = c + dc[d];
                        if (nr >= 0 && nr < 4 && nc >= 0 && nc < 4 && b[nr][nc] == ' ')
                        {
                            b[r][c] = ' ';
                            b[nr][nc] = cur;
                            best = std::min(best, minimax(b, depth - 1, alpha, beta, true));
                            b[nr][nc] = ' ';
                            b[r][c] = cur;
                            beta = std::min(beta, best);
                            if (beta <= alpha)
                            {
                                return best;
                            }
                        }
                    }
                }
            }
        }
        return (best == std::numeric_limits<int>::max()) ? 0 : best;
    }
}

std::optional<bgf::Move<char>> SafeFourByFourAIPlayer::choose_move()
{
    const bgf::Board<char>* board = get_board_ptr();
    if (!board)
    {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> moves = board->get_valid_moves(symbol);
    if (moves.empty())
    {
        return std::nullopt;
    }

    std::vector<std::vector<char>> sim = board->get_board_matrix();
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = moves[0];

    for (const auto& m : moves)
    {
        int fx = m.get_from_x().value();
        int fy = m.get_from_y().value();
        int tx = m.get_x();
        int ty = m.get_y();

        sim[fx][fy] = ' ';
        sim[tx][ty] = symbol;
        int score = minimax(sim, 3, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim[tx][ty] = ' ';
        sim[fx][fy] = symbol;

        if (score > best_score)
        {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}
