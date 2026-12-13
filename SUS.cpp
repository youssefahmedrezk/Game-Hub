#include "SUS.h"

SUSBoard::SUSBoard() :bgf::Board<char>(3, 3, BLANK)
{ }

int SUSBoard::count_SUS(int x, int y) const
{
    int count = 0;
    char s = board[x][y];

    if (s == 'S')
    {
        for (int dx = -1; dx <= 1; ++dx)
        {
            for (int dy = -1; dy <= 1; ++dy)
            {
                if (dx == 0 && dy == 0) continue;

                int x1 = x + dx;
                int y1 = y + dy;

                int x2 = x + 2 * dx;
                int y2 = y + 2 * dy;

                if (in_bounds(x1, y1) && in_bounds(x2, y2) 
                    && board[x1][y1] == 'U'
                    && board[x2][y2] == 'S')
                {
                    count++;
                }
            }
        }
    }
    if (s == 'U')
    {
        if (in_bounds(x, y - 1) && in_bounds(x, y + 1) && board[x][y - 1] == 'S' && board[x][y + 1] == 'S')
            count++;

        if (in_bounds(x+1, y) && in_bounds(x - 1, y) && board[x + 1][y] == 'S' && board[x - 1][y] == 'S')
            count++;

        if (in_bounds(x - 1 , y - 1) && in_bounds(x + 1, y + 1) && board[x - 1][y - 1] == 'S' && board[x + 1][y + 1] == 'S')
            count++;

        if (in_bounds(x + 1, y - 1) && in_bounds(x - 1, y + 1) && board[x + 1][y - 1] == 'S' && board[x - 1][y + 1] == 'S')
            count++;

    }
    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) 
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();


    if (!in_bounds(x, y) || board[x][y] != BLANK || (sym != 'S' && sym != 'U'))
    {
        return false;
    }


    board[x][y] = sym;
    ++n_moves;
    
    int count = count_SUS(x, y);
    if (sym == 'S') S_score += count;
    else U_score += count;
 
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const 
{
    if (n_moves != 9)
        return false;

    char p1 = player.get_symbol();
    char p2 = (p1 == 'S') ? 'U' : 'S';

    return get_score(p1) > get_score(p2);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const
{
    if (n_moves != 9)
        return false;

    char p1 = player.get_symbol();
    char p2 = (p1 == 'S') ? 'U' : 'S';

    return get_score(p1) < get_score(p2);
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const 
{
    if (n_moves != 9)
        return false;

    char p1 = player.get_symbol();
    char p2 = (p1 == 'S') ? 'U' : 'S';

    return get_score(p1) == get_score(p2);
}

int SUSBoard::get_score(char symbol) const
{
    if (symbol == 'S') return S_score;
    else return U_score;
}


bool SUSBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
    {
        return false;
    }

    char sym = board[x][y];
    int pts = count_SUS(x, y);

    if (sym == 'S') S_score -= pts;
    else            U_score -= pts;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const 
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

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

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const 
{
    return std::make_unique<SUSBoard>(*this);
}




int SUSMinimaxPlayer::minimax(SUSBoard& b, char turn, char me, char other, int alpha, int beta) const
{
    if (b.get_n_moves() == 9)
        return b.get_score(me) - b.get_score(other);

    char next = (turn == me) ? other : me;
    auto moves = b.get_valid_moves(turn);

    if (turn == me)
    {
        int best = INT_MIN;
        for (auto& m : moves)
        {
            b.update_board(m);
            best = std::max(best, minimax(b, next, me, other, alpha, beta));
            b.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else
    {
        int best = INT_MAX;
        for (auto& m : moves)
        {
            b.update_board(m);
            best = std::min(best, minimax(b, next, me, other, alpha, beta));
            b.undo_move(m);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move()
{
    auto* real = dynamic_cast<const SUSBoard*>(this->get_board_ptr());
    if (!real) return std::nullopt;

    SUSBoard work(*real);                 
    char me = this->get_symbol();    
    char other = (me == 'S') ? 'U' : 'S';

    std::optional<bgf::Move<char>> bestMove;
    int bestScore = INT_MIN;

    for (auto& m : work.get_valid_moves(me))
    {
        work.update_board(m);
        int score = minimax(work, other, me, other, INT_MIN, INT_MAX);
        work.undo_move(m);

        if (score > bestScore)
        {
            bestScore = score;
            bestMove = m;
        }
    }
    return bestMove;
}





SUSConsoleUI::SUSConsoleUI(): bgf::ConsoleUI<char>(3) 
{}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() 
{
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) 
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return 
    {
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) 
{
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
