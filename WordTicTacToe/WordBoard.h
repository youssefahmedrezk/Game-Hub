#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>
using namespace std;
using namespace bgf;

class WordBoard : public Board<char> {
private:
    static constexpr char BLANK = ' ';
    static inline unordered_set<string> dictionary;

    static bool is_word(char a, char b, char c);
    bool has_word() const;

public:
    WordBoard();

    static bool load_dictionary(const string& path);

    bool update_board(const Move<char>& move) override;
    bool undo_move(const Move<char>& move) override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
    unique_ptr<Board<char>> clone() const override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;
};

class WordMinimaxPlayer : public Player<char> {
private:
    char opponent_symbol() const;
    int minimax(Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    WordMinimaxPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class WordConsoleUI : public ConsoleUI<char> {
public:
    WordConsoleUI();
    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};