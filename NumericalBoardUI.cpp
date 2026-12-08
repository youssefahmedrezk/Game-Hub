#include "NumericalBoardUI.h"
#include <iomanip>
#include <iostream>
#include <limits>

NumericalConsoleUI::NumericalConsoleUI() : bgf::ConsoleUI<int>(3) {}

int NumericalConsoleUI::read_int_in_range(const std::string& prompt, int min_val, int max_val) {
    int value = 0;
    std::cout << prompt;
    while (!(std::cin >> value) || value < min_val || value > max_val) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter an integer between "
                  << min_val << " and " << max_val << ": ";
    }
    return value;
}

std::shared_ptr<bgf::Player<int>> NumericalConsoleUI::create_single_player(const std::string& label, int symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::AI) {
        display_message("Smart AI is not available. Switching to Random computer player.");
        type = bgf::PlayerType::RANDOM;
    }
    if (type == bgf::PlayerType::RANDOM) {
        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
    }
    return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::cout << "\n--- Numerical Tic Tac Toe player setup ---\n"
              << "Player 1 (symbol 1) uses odd numbers: 1,3,5,7,9\n"
              << "Player 2 (symbol 2) uses even numbers: 2,4,6,8\n";
    return {
        create_single_player("Player 1", 1),
        create_single_player("Player 2", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    std::string parity_hint = (player.get_symbol() % 2 == 1) ? "odd" : "even";
    std::cout << "\n" << player.get_name() << "'s turn (" << parity_hint << " numbers)\n";
    int row = read_int_in_range("Enter row (0 to 2): ", 0, 2);
    int col = read_int_in_range("Enter column (0 to 2): ", 0, 2);
    int number = read_int_in_range("Enter value (1 to 9): ", 1, 9);
    return bgf::Move<int>(row, col, number);
}

void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    std::cout << "\n    ";
    for (int j = 0; j < cols; ++j)
        std::cout << std::setw(cell_width + 1) << j;
    std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";

    for (int i = 0; i < rows; ++i) {
        std::cout << std::setw(2) << i << " |";
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] == 0)
                std::cout << std::setw(cell_width) << " " << " |";
            else
                std::cout << std::setw(cell_width) << matrix[i][j] << " |";
        }
        std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";
    }
    std::cout << std::endl;
}
