#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
private:
    int read_int_in_range(const std::string& prompt, int min_val, int max_val);
    std::shared_ptr<bgf::Player<int>> create_single_player(const std::string& label, int symbol);

public:
    NumericalConsoleUI();
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
};
