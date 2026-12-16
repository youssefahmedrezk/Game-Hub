#pragma once
#include "BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace std;
using namespace bgf;

class FiveByFiveBoard : public Board<char> {

private:
    static constexpr char BLANK = ' ';

public:
    FiveByFiveBoard();

    static int counter(const vector<vector<char>>& b, char s);

    bool update_board(const Move<char>& move) override;
    bool undo_move(const Move<char>& move) override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
    unique_ptr<Board<char>> clone() const override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;
    bool is_lose(const Player<char>& player) const override;
};

class FiveByFiveMinimaxPlayer : public Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const Board<char>& b) const;
    int minimax(Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    FiveByFiveMinimaxPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class FiveByFiveConsoleUI : public ConsoleUI<char> {
public:
    FiveByFiveConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};