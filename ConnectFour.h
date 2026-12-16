#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <cstdlib>

class ConnectFourBoard : public bgf::Board<char>
{
	static constexpr char BLANK = ' ';

public:
	ConnectFourBoard();

	bool update_board(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_lose(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;
	bool check_win(char sym) const;

	bool undo_move(const bgf::Move<char>& move) override;
	std::unique_ptr<bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

};

class ConnectFourConsoleUI : public bgf::ConsoleUI<char>
{
public:
	ConnectFourConsoleUI();

	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

	void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
};

class ConnectFourMinimaxPlayer : public bgf::Player<char>
{
	int depth_limit;

	int evaluate(const ConnectFourBoard& b, char me, char other) const;
	int minimax(ConnectFourBoard& b, int depth, bool maximizing,
		char me, char other, int alpha, int beta) const;

public:
	ConnectFourMinimaxPlayer(std::string name, char symbol, int depth = 5)
		: bgf::Player<char>(name, symbol, bgf::PlayerType::AI), depth_limit(depth) {}

	std::optional<bgf::Move<char>> choose_move() override;
};