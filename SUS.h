#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <climits>

class SUSBoard : public bgf::Board<char>
{
    static constexpr char BLANK = ' ';
    int S_score = 0;
    int U_score = 0;

    int count_SUS(int x, int y) const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    int get_score(char symbol) const;

    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char>
{
public:
    SUSConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};


class SUSMinimaxPlayer : public bgf::Player<char>
{
    int minimax(SUSBoard& b, char turn, char me, char other, int alpha, int beta) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override;
};