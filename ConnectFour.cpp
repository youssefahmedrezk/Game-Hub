#include "ConnectFour.h"

ConnectFourBoard ::ConnectFourBoard() :bgf::Board<char>(6,7,BLANK)
{ }


bool ConnectFourBoard::update_board(const bgf::Move<char>& move)
{
	int col = move.get_y();

	if (!in_bounds(0, col))
		return false;

	for (int r = rows - 1; r >= 0; --r)
	{
		if (board[r][col] == BLANK)
		{
			board[r][col] = move.get_symbol();
			n_moves++;
			return true;
		}
	}
	return false;
}

bool ConnectFourBoard::undo_move(const bgf::Move<char>& move)
{
	int col = move.get_y();

	if (!in_bounds(0, col))
		return false;

	for (int r = 0; r < rows; ++r)
	{
		if (board[r][col] != BLANK)
		{
			board[r][col] = BLANK;
			n_moves--;
			return true;
		}
	}
	return false;
}

bool ConnectFourBoard::is_win(const bgf::Player<char>& player) const
{
	return check_win(player.get_symbol());
}

bool ConnectFourBoard::check_win(char sym) const
{
	for (int r = 0; r < rows; ++r)
	{
		for (int c = 0; c <= columns - 4; ++c)
		{
			if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym && board[r][c + 3] == sym)
				return true;
		}
	}

	for (int r = 0; r <= rows - 4; ++r)
	{
		for (int c = 0; c < columns; ++c)
		{
			if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym && board[r + 3][c] == sym)
				return true;
		}
	}

	for (int r = 0; r <= rows - 4; ++r)
	{
		for (int c = 0; c <= columns - 4; ++c)
		{
			if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym && board[r + 3][c + 3] == sym)
				return true;
		}
	}

	for (int r = 0; r <= rows - 4; ++r)
	{
		for (int c = 3; c < columns; ++c)
		{
			if (board[r][c] == sym && board[r + 1][c - 1] == sym && board[r + 2][c - 2] == sym && board[r + 3][c - 3] == sym)
				return true;
		}
	}

	return false;
}


bool ConnectFourBoard::is_lose(const bgf::Player<char>& player) const
{
	return false;
}
bool ConnectFourBoard::is_draw(const bgf::Player<char>& player) const
{
	return n_moves == rows * columns && !is_win(player);
}


std::unique_ptr<bgf::Board<char>> ConnectFourBoard::clone() const
{
	return std::make_unique<ConnectFourBoard>(*this);
}


std::vector<bgf::Move<char>> ConnectFourBoard::get_valid_moves(char symbol) const
{
	std::vector<bgf::Move<char>> moves;
	moves.reserve(columns);

	for (int c = 0; c < columns; ++c)
	{
		if (board[0][c] == BLANK)
			moves.emplace_back(0, c, symbol);
	}
	return moves;
}




ConnectFourConsoleUI ::ConnectFourConsoleUI() : bgf::ConsoleUI<char>(3)
{ }

std::array <std::shared_ptr<bgf::Player<char>>, 2> ConnectFourConsoleUI::setup_players()
{
	auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
	{
			std::string name = prompt_player_name(label);
			bgf::PlayerType type = prompt_player_type(label);

		switch (type)
		{
		case bgf::PlayerType::RANDOM:
			return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
		case bgf::PlayerType::AI:
			return std::make_shared<ConnectFourMinimaxPlayer>(name, symbol);
		case bgf::PlayerType::HUMAN:
		default:
			return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
		}
	};

	return 
	{
		create_player("Player X", 'X'),
		create_player("Player O", 'O')
	};
}

std::optional<bgf::Move<char>> ConnectFourConsoleUI::get_human_move(const bgf::Player<char>& player)
{
	int col;
	std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
		<< "), enter column (0 to 6): ";

	while (!(std::cin >> col) || col < 0 || col > 6) 
	{
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Invalid input. Enter a number between 0 and 6: ";
	}

	return bgf::Move<char>(0, col, player.get_symbol());
}


void ConnectFourConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const
{
	if (matrix.empty() || matrix[0].empty()) return;

	int rows = static_cast<int>(matrix.size());
	int cols = static_cast<int>(matrix[0].size());
	int step = cell_width + 2;

	std::cout << "\n  ";
	for (int j = 0; j < cols; ++j)
		std::cout << std::setw(step) << j;
	std::cout << "\n   " << std::string(step * cols, '-') << "\n";

	for (int i = 0; i < rows; ++i)
	{
		std::cout << std::setw(2) << i << " |";
		for (int j = 0; j < cols; ++j)
			std::cout << std::setw(cell_width) << matrix[i][j] << " |";
		std::cout << "\n   " << std::string(step * cols, '-') << "\n";
	}
	std::cout << std::endl;
}




// Smart Ai
namespace
{
	const int WIN_SCORE = 100000;
	const int INF = 1000000;

	void order_by_center(std::vector<bgf::Move<char>>& moves, int columns)
	{
		int center = (columns - 1) / 2;
		std::sort(moves.begin(), moves.end(),
			[center](const bgf::Move<char>& a, const bgf::Move<char>& b)
			{
				return std::abs(a.get_y() - center) < std::abs(b.get_y() - center);
			});
	}
}

int ConnectFourMinimaxPlayer::evaluate(const ConnectFourBoard& b, char me, char other) const
{
	const int R = b.get_rows();
	const int C = b.get_columns();
	int score = 0;

	for (int r = 0; r < R; ++r)
		if (b.get_cell(r, C / 2) == me)
			score += 3;

	const int dirs[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };

	for (int r = 0; r < R; ++r)
	{
		for (int c = 0; c < C; ++c)
		{
			for (int d = 0; d < 4; ++d)
			{
				int dx = dirs[d][0];
				int dy = dirs[d][1];

				if (!b.in_bounds(r + 3 * dx, c + 3 * dy))
					continue;

				int mine = 0, theirs = 0;
				for (int k = 0; k < 4; ++k)
				{
					char ch = b.get_cell(r + k * dx, c + k * dy);
					if (ch == me)         ++mine;
					else if (ch == other) ++theirs;
				}

				if (mine > 0 && theirs > 0)   
					continue;

				if (mine == 3)        score += 5;
				else if (mine == 2)   score += 2;

				if (theirs == 3)      score -= 4;
				else if (theirs == 2) score -= 1;
			}
		}
	}
	return score;
}

int ConnectFourMinimaxPlayer::minimax(ConnectFourBoard& b, int depth, bool maximizing,
	char me, char other, int alpha, int beta) const
{
	if (b.check_win(me))    return  WIN_SCORE + depth;
	if (b.check_win(other)) return -WIN_SCORE - depth;
	if (b.get_n_moves() == b.get_rows() * b.get_columns()) return 0;

	if (depth == 0)
		return evaluate(b, me, other);

	char turn = maximizing ? me : other;
	auto moves = b.get_valid_moves(turn);
	order_by_center(moves, b.get_columns());

	if (maximizing)
	{
		int best = -INF;
		for (auto& m : moves)
		{
			b.update_board(m);
			best = std::max(best, minimax(b, depth - 1, false, me, other, alpha, beta));
			b.undo_move(m);
			alpha = std::max(alpha, best);
			if (beta <= alpha) break;
		}
		return best;
	}
	else
	{
		int best = INF;
		for (auto& m : moves)
		{
			b.update_board(m);
			best = std::min(best, minimax(b, depth - 1, true, me, other, alpha, beta));
			b.undo_move(m);
			beta = std::min(beta, best);
			if (beta <= alpha) break;
		}
		return best;
	}
}

std::optional<bgf::Move<char>> ConnectFourMinimaxPlayer::choose_move()
{
	auto* real = dynamic_cast<const ConnectFourBoard*>(this->get_board_ptr());
	if (!real) return std::nullopt;

	ConnectFourBoard work(*real);
	char me = this->get_symbol();
	char other = (me == 'X') ? 'O' : 'X';

	auto moves = work.get_valid_moves(me);
	order_by_center(moves, work.get_columns());

	std::optional<bgf::Move<char>> bestMove;
	int bestScore = -INF - 1;

	for (auto& m : moves)
	{
		work.update_board(m);
		int score = minimax(work, depth_limit - 1, false, me, other, -INF, INF);
		work.undo_move(m);

		if (score > bestScore)
		{
			bestScore = score;
			bestMove = m;
		}
	}
	return bestMove;
}