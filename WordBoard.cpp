#include "WordBoard.h"
#include <cctype>
#include <fstream>
using namespace std;
using namespace bgf;

WordBoard::WordBoard()
    : Board<char>(3, 3, BLANK) {
}

bool WordBoard::load_dictionary(const string& path) {
    ifstream file(path);
    if (!file) {
        return false;
    }

    string word;
    while (file >> word) {
        for (char& ch : word) {
            ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
        }
        dictionary.insert(word);
    }
    return !dictionary.empty();
}

bool WordBoard::is_word(char a, char b, char c) {
    if (a == BLANK || b == BLANK || c == BLANK) {
        return false;
    }

    string word = { a, b, c };
    if (dictionary.count(word)) {
        return true;
    }

    reverse(word.begin(), word.end());
    return dictionary.count(word) > 0;
}

bool WordBoard::has_word() const {
    for (int i = 0; i < 3; ++i) {
        if (is_word(board[i][0], board[i][1], board[i][2]) ||
            is_word(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    return is_word(board[0][0], board[1][1], board[2][2]) ||
           is_word(board[0][2], board[1][1], board[2][0]);
}

bool WordBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = toupper(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != BLANK || !isalpha(letter)) {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

vector<Move<char>> WordBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (char c = 'A'; c <= 'Z'; ++c) {
                    moves.emplace_back(i, j, c);
                }
            }
        }
    }
    return moves;
}

unique_ptr<Board<char>> WordBoard::clone() const {
    return make_unique<WordBoard>(*this);
}

bool WordBoard::is_win(const Player<char>& player) const {
    return has_word();
}

bool WordBoard::is_draw(const Player<char>& player) const {
    return n_moves == 9 && !has_word();
}

WordMinimaxPlayer::WordMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI) {}

char WordMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int WordMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    if (sim_board.is_win(*this)) {
        return is_maximizing ? depth - 10 : 10 - depth;
    }
    if (depth == 2 || sim_board.is_draw(*this)) {
        return 0;
    }

    if (is_maximizing) {
        int best_score = -1000;
        for (const auto& m : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(m);
            best_score = max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(m);
        }
        return best_score;
    }
    else {
        int best_score = 1000;
        for (const auto& m : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(m);
            best_score = min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(m);
        }
        return best_score;
    }
}

optional<Move<char>> WordMinimaxPlayer::choose_move() {
    const Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    unique_ptr<Board<char>> sim_board = board->clone();
    vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = -1000;
    optional<Move<char>> best_move = candidates[0];

    for (const auto& m : candidates) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

WordConsoleUI::WordConsoleUI()
    : ConsoleUI<char>(3) {
}

array<shared_ptr<Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type) {
        case PlayerType::RANDOM:
            return make_shared<RandomPlayer<char>>(name, symbol);
        case PlayerType::AI:
            return make_shared<WordMinimaxPlayer>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}

optional<Move<char>> WordConsoleUI::get_human_move(const Player<char>& player) {
    int x, y;
    char letter;
    cout << "\n" << player.get_name() << ", enter x, y (0 to 2) and a letter: ";

    while (!(cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 || !isalpha(letter)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter two numbers between 0 and 2 and a letter: ";
    }

    return Move<char>(x, y, toupper(letter));
}
