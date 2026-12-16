#pragma once

#include "BoardGame_Framework.h"
#include <random>
#include <vector>

class SafeRandomCharPlayer : public bgf::Player<char>
{
    std::mt19937 rng;

public:
    SafeRandomCharPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class InfinityMinimaxPlayer : public bgf::Player<char>
{
    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& b) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    InfinityMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class MemoryMinimaxPlayer : public bgf::Player<char>
{
    std::vector<std::vector<char>> known_board;
    char opponent_symbol() const;
    int minimax(std::vector<std::vector<char>>& b, int moves_count, int depth, int alpha, int beta, bool is_maximizing) const;
    bool check_win_matrix(const std::vector<std::vector<char>>& b, char s) const;

public:
    MemoryMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class NumericalMinimaxPlayer : public bgf::Player<int>
{
    int evaluate(const bgf::Board<int>& b) const;
    int minimax(bgf::Board<int>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    NumericalMinimaxPlayer(std::string name, int symbol);
    std::optional<bgf::Move<int>> choose_move() override;
};

class SafeFourByFourAIPlayer : public bgf::Player<char>
{
    char opponent_symbol() const;
    int minimax(std::vector<std::vector<char>>& b, int depth, int alpha, int beta, bool is_maximizing) const;
    bool check_win(const std::vector<std::vector<char>>& b, char s) const;

public:
    SafeFourByFourAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};
