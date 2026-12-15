#include "FiveByFiveBoard.h"
#include <algorithm>
#include <iostream>
#include <limits>
using namespace std;
using namespace bgf;

FiveByFiveBoard::FiveByFiveBoard()
    : Board<char>(5, 5, BLANK) {
}

int FiveByFiveBoard::counter(const vector<vector<char>>& b, char s) {
    int count = 0;

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (b[i][j] == s && b[i][j + 1] == s && b[i][j + 2] == s) {
                count++;
            }
        }
    }

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (b[i][j] == s && b[i + 1][j] == s && b[i + 2][j] == s) {
                count++;
            }
        }
    }

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (b[i][j] == s && b[i + 1][j + 1] == s && b[i + 2][j + 2] == s) {
                count++;
            }
        }
    }

    for (int i = 0; i < 3; ++i) {
        for (int j = 2; j < 5; ++j) {
            if (b[i][j] == s && b[i + 1][j - 1] == s && b[i + 2][j - 2] == s) {
                count++;
            }
        }
    }

    return count;
}

bool FiveByFiveBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

vector<Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

unique_ptr<Board<char>> FiveByFiveBoard::clone() const {
    return make_unique<FiveByFiveBoard>(*this);
}

bool FiveByFiveBoard::is_win(const Player<char>& player) const {
    char s = player.get_symbol();

    if (n_moves < 24) {
        return false;
    }
    int x_count = counter(board, 'X');
    int o_count = counter(board, 'O');
    if (s == 'X') {
        return x_count > o_count;
    }

    if (s == 'O') {
        return o_count > x_count;
    }

    return false;
}

bool FiveByFiveBoard::is_draw(const Player<char>& player) const {
    return n_moves == 24 && counter(board, 'X') == counter(board, 'O');
}

bool FiveByFiveBoard::is_lose(const Player<char>& player) const {
    char s = player.get_symbol();
    if (n_moves < 24) {
        return false;
    }
    int x_count = counter(board, 'X');
    int o_count = counter(board, 'O');
    if (s == 'X') {
        return x_count < o_count;
    }

    if (s == 'O') {
        return o_count < x_count;
    }

    return false;
}

FiveByFiveMinimaxPlayer::FiveByFiveMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI) {}

char FiveByFiveMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FiveByFiveMinimaxPlayer::evaluate(const Board<char>& b) const {
    return FiveByFiveBoard::counter(b.get_board_matrix(), this->symbol)
         - FiveByFiveBoard::counter(b.get_board_matrix(), opponent_symbol());
}

int FiveByFiveMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    if (depth == 0 || sim_board.get_n_moves() >= 24)
        return evaluate(sim_board);

    if (is_maximizing) {
        int best_score = -1000;
        for (const auto& m : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(m);
            best_score = max(best_score, minimax(sim_board, depth - 1, false));
            sim_board.undo_move(m);
        }
        return best_score;
    }
    else {
        int best_score = 1000;
        for (const auto& m : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(m);
            best_score = min(best_score, minimax(sim_board, depth - 1, true));
            sim_board.undo_move(m);
        }
        return best_score;
    }
}

optional<Move<char>> FiveByFiveMinimaxPlayer::choose_move() {
    const Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    unique_ptr<Board<char>> sim_board = board->clone();
    vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = -1000;
    optional<Move<char>> best_move = candidates[0];

    for (const auto& m : candidates) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, 3, false);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : ConsoleUI<char>(3) {
}

array<shared_ptr<Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type) {
        case PlayerType::RANDOM:
            return make_shared<RandomPlayer<char>>(name, symbol);
        case PlayerType::AI:
            return make_shared<FiveByFiveMinimaxPlayer>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<Move<char>> FiveByFiveConsoleUI::get_human_move(const Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return Move<char>(x, y, player.get_symbol());
}