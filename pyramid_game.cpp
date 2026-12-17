#include "pyramid_game.h"
#include <algorithm>
#include <iostream>
#include <limits>
PyramidBoard::PyramidBoard():bgf::Board<char>(3,5,BLANK){
    board[0][0] = UNUSED;
    board[0][1] = UNUSED;
    board[0][3] = UNUSED;
    board[0][4] = UNUSED;
    board[1][0] = UNUSED;
    board[1][4] = UNUSED;
}
bool PyramidBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x();
    int y = move.get_y();
    if(!in_bounds(x,y)|| board[x][y] != BLANK){
        return false;
    }
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}
bool PyramidBoard::undo_move(const bgf::Move<char>& move){
    int x = move.get_x();
    int y = move.get_y();
    if(!in_bounds(x,y)|| board[x][y]== BLANK || board[x][y] == UNUSED){
        return false;
    }
    board[x][y] = BLANK;
    --n_moves;
    return true;
}
bool PyramidBoard::line_is_full(int r1, int c1 ,int r2,int c2,int r3,int c3,char s)const{
    return board[r1][c1] == s && board[r2][c2] == s && board[r3][c3] == s;
}
bool PyramidBoard::is_win(const bgf::Player<char>& player) const{
    char s = player.get_symbol();
    if (line_is_full(1,1,1,2,1,3,s))
    return true;
    if (line_is_full(2,0,2,1,2,2,s))
    return true;
    if (line_is_full(2,1,2,2,2,3,s))
    return true;
    if (line_is_full(2,2,2,3,2,4,s))
    return true;
    if (line_is_full(0,2,1,2,2,2,s))
    return true;
    if (line_is_full(0,2,1,1,2,0,s))
    return true;
    if (line_is_full(0,2,1,3,2,4,s))
    return true;
    return false;
}
bool PyramidBoard::is_draw(const bgf::Player<char>& player)const{
    return n_moves == 9 && ! is_win(player);
}
std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const{
    return std::make_unique<PyramidBoard>(*this);
}
std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol)const{
    std::vector<bgf::Move<char>> moves;
    for(int i= 0; i< rows; ++i){
        for(int j= 0; j< columns; ++j){
            if(board[i][j] == BLANK){
                moves.emplace_back(i,j,symbol);
            }
        }
    }
    return moves;
}

PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol):bgf::Player<char>(std::move
(name),symbol,bgf::PlayerType:: AI){
}
char PyramidMinimaxPlayer::opponent_symbol() const{
    return (this->symbol == 'x' || this->symbol == 'X') ? ((this->symbol == 'x') ? 'o' : 'O') : 'x';
}
int PyramidMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing)const{
    bgf::Player<char> me (this->name,this->symbol,bgf::PlayerType::AI);
    bgf::Player<char> oppo ("opponent",opponent_symbol(),bgf::PlayerType::HUMAN);
    if(sim_board.is_win(me))
        return 10 - depth;
    if(sim_board.is_win(oppo))
        return depth - 10;
    if(sim_board.is_draw(me))
        return 0;
    if(is_maximizing){
        int best = std::numeric_limits<int>::min();
        for(const auto& move : sim_board.get_valid_moves(this->symbol)){
            sim_board.update_board(move);
            best = std::max(best, minimax(sim_board, depth +1, false));
            sim_board.undo_move(move);
        }
        return best;
    }
    else{
        int best = std::numeric_limits<int>::max();
        for(const auto& move : sim_board.get_valid_moves(opponent_symbol())){
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board,depth +1,true));
            sim_board.undo_move(move);
        }
        return best;
    }
}
std::optional<bgf::Move<char>>PyramidMinimaxPlayer::choose_move(){
    const bgf::Board<char>*board = this->get_board_ptr();
    if (!board)
        return std::nullopt;
    std::unique_ptr<bgf::Board<char>>  sim_board = board->clone();
    if(!sim_board) return std::nullopt;
    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(this->symbol);
    if(moves.empty())
        return std::nullopt;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    for(const auto& move : moves){
        sim_board->update_board(move);
        int score = minimax(*sim_board,0,false);
        sim_board->undo_move(move);
        if(score > best_score){
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


PyramidConsoleUI::PyramidConsoleUI():bgf::ConsoleUI<char>(3){

}
std::array<std::shared_ptr<bgf::Player<char>>,2> PyramidConsoleUI::setup_players(){
    auto create_player =[this] (const std::string& label,char symbol) -> std::shared_ptr<bgf::Player
    <char>>{
        std::string name =prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch(type){
            case bgf::PlayerType::RANDOM:return std::make_shared<bgf::RandomPlayer<char>>(name,symbol);
            case bgf::PlayerType::AI:
            return std ::make_shared<PyramidMinimaxPlayer>(name ,symbol);
            case bgf::PlayerType::HUMAN:
            default:return std::make_shared<bgf::Player<char>>(name,symbol,bgf::PlayerType::HUMAN);
        }
    };
    return{
        create_player("player x",'x'), create_player("player o",'o')
    };
}
std::optional<bgf::Move<char>>PyramidConsoleUI::get_human_move(const bgf::Player<char>& player){
    int x,y;
    std::cout<<"\n"<< player.get_name()<<"(" <<player.get_symbol()<<"),enter row and column";
    while (!(std::cin>>x>>y)|| x <0 || x>2 ||y<0 || y>4){
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
        std::cout<< "invalid input";
    }
    return bgf::Move<char>(x,y,player.get_symbol());
}
