#include "Infinity.h"

InfinityBoard::InfinityBoard() : bgf::Board<char>(3, 3, BLANK)
{ }

bool InfinityBoard::check_win(char sym) const
{
    char s = sym;
    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s))
        {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const 
{
    return check_win(player.get_symbol());
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const 
{
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const 
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) 
    {
        for (int j = 0; j < columns; ++j) 
        {
            if (board[i][j] == BLANK) 
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || (sym != 'X' && sym != 'O')) 
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    history.push_back({ x,y });

    if (check_win(sym))
        return true;

    if (history.size() > 6)
    {
        auto [ox, oy] = history.front();
        board[ox][oy] = BLANK;
        history.pop_front();
    }
    return true;
}

std::vector<std::vector<char>> InfinityBoard::get_display_matrix() const
{
    auto temp = board;

    if (history.size() >= 6)
    {
        auto [r, c] = history.front();
        if (temp[r][c] == 'X') temp[r][c] = 'x';
        else temp[r][c] = 'o';
    }
    return temp;
}





InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) 
{}


bgf::PlayerType InfinityConsoleUI::prompt_player_type(const std::string& label)
{
    std::cout << "Choose " << label << " type:\n"
        << "1. Human\n"
        << "2. Random Computer\n> ";

    int choice = 1;
    while (!(std::cin >> choice) || choice < 1 || choice > 2)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }

    return (choice == 2) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players()
{
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> 
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return 
    {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) 
{
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) 
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
