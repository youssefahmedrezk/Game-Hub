#include "FourByFour.h"
#include <cstdlib>
#include <iostream>
#include <limits>

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4, BLANK) {
    board[0][0] = 'O';
    board[0][1] = 'X';
    board[0][2] = 'O';
    board[0][3] = 'X';
    board[3][0] = 'X';
    board[3][1] = 'O';
    board[3][2] = 'X';
    board[3][3] = 'O';
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }
    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }
    if (board[from_x][from_y] != sym || board[to_x][to_y] != BLANK) {
        return false;
    }

    int dx = std::abs(to_x - from_x);
    int dy = std::abs(to_y - from_y);
    if (dx + dy != 1) {
        return false;
    }

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // horizontal
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s) {
                return true;
            }
        }
    }
    // vertical
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s) {
                return true;
            }
        }
    }
    // diagonal (down-right)
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) {
                return true;
            }
        }
    }
    // diagonal (down-left)
    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c < 4; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s) {
                return true;
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    // Stalemate: the player who must move next has no legal move -> draw
    // (otherwise the game would freeze forever).
    char next = (player.get_symbol() == 'X') ? 'O' : 'X';
    return get_valid_moves(next).empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    int dr[4] = { -1, 1, 0, 0 };
    int dc[4] = { 0, 0, -1, 1 };
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] == symbol) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d];
                    int nc = c + dc[d];
                    if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                        moves.emplace_back(nr, nc, symbol, r, c);
                    }
                }
            }
        }
    }
    return moves;
}
FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X' || this->symbol == 'x') ? 'O' : 'X';
}

int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> ai_player("AI", this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_player("OPP", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(ai_player)) {
        return 100 + depth;
    }
    if (sim_board.is_win(opp_player)) {
        return -100 - depth;
    }
    if (sim_board.is_draw(ai_player) || depth == 0) {
        return 0;
    }

    char current_sym = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current_sym);
    if (moves.empty()) {
        return 0;
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            auto next_board = sim_board.clone();
            if (!next_board || !next_board->update_board(move)) {
                continue;
            }
            int score = minimax(*next_board, depth - 1, alpha, beta, false);
            best = std::max(best, score);
            alpha = std::max(alpha, best);
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            auto next_board = sim_board.clone();
            if (!next_board || !next_board->update_board(move)) {
                continue;
            }
            int score = minimax(*next_board, depth - 1, alpha, beta, true);
            best = std::min(best, score);
            beta = std::min(beta, best);
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> moves = board->get_valid_moves(this->symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : moves) {
        auto sim_board = board->clone();
        if (!sim_board || !sim_board->update_board(move)) {
            continue;
        }
        int score = minimax(*sim_board, 3, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        if (score > best_score || !best_move.has_value()) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

FourByFourConsoleUI::FourByFourConsoleUI() : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        if (type == bgf::PlayerType::AI) {
    return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
}
return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };
    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;
    std::cout << "\n" << player.get_name() << "(" << player.get_symbol() << ")\n";
    std::cout << "enter piece (row col): ";
    while (!(std::cin >> from_x >> from_y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "invalid input. enter piece (row col): ";
    }
    std::cout << "enter the target cell (row col): ";
    while (!(std::cin >> to_x >> to_y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "invalid input. enter 2 numbers (0 to 3): ";
    }
    return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
}
