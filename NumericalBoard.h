#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <vector>
using namespace bgf;
using namespace std ;
class NumericalBoard : public Board<int> {
private:
    static constexpr int BLANK = 0;
    bool used[10];
public:
    NumericalBoard();
    bool update_board(const Move<int>& move) override;
    bool undo_move(const Move<int>& move) override;
    bool is_win(const Player<int>& player) const override;
    bool is_draw(const Player<int>& player) const override;
    unique_ptr<Board<int>> clone() const override;
    vector<Move<int>> get_valid_moves(int symbol) const override;
};