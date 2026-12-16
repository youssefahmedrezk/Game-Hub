#pragma once

#include "BoardGame_Framework.h"

class DiamondBoard : public bgf::Board<char>
{
    static constexpr char BLANK = ' ';
    static constexpr char INVALID = '#';
    static constexpr int SIZE = 7;
    static constexpr int CELLS = 25;

    bool has_win(char s) const;

public:
    DiamondBoard();

    static bool is_playable(int x, int y);

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondPlayer : public bgf::Player<char>
{
    static constexpr int MAX_DEPTH = 4;

    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& b) const;
    int search(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    DiamondPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char>
{
public:
    DiamondConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
};