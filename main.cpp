#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include "BoardGame_Framework.h"
#include "MemoryGame.h"
#include "NumericalBoard.h"
#include "NumericalBoardUI.h"
using namespace std;
using namespace bgf;

int ask(const string& question, int low, int high) {
    int n;
    cout << question;
    while (!(cin >> n) || n < low || n > high) {
        if (cin.eof()) {
            exit(0);
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Wrong input. Enter a number from " << low << " to " << high << ": ";
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return n;
}

template <typename T>
shared_ptr<Player<T>> make_player(string name, T symbol) {
    int type = ask(name + " - 1 = Human, 2 = Computer: ", 1, 2);
    if (type == 1) {
        return make_shared<Player<T>>(name, symbol, PlayerType::HUMAN);
    }
    return make_shared<RandomPlayer<T>>(name, symbol);
}

template <typename T, typename BoardType, typename UIType>
void play(T symbol1, T symbol2) {
    shared_ptr<Player<T>> p1 = make_player<T>("Player 1", symbol1);
    shared_ptr<Player<T>> p2 = make_player<T>("Player 2", symbol2);
    shared_ptr<BoardType> board = make_shared<BoardType>();
    shared_ptr<UIType> ui = make_shared<UIType>();
    GameEngine<T> game(board, { p1, p2 }, ui);
    game.run();
}

int main() {
    while (true) {
        cout << "\nGAME HUB\n"
             << "1. Memory Tic-Tac-Toe\n"
             << "2. Numerical Tic-Tac-Toe (P1 = odd, P2 = even)\n"
             << "0. Quit\n";
        int choice = ask("Choose: ", 0, 2);
        if (choice == 1) {
            play<char, MemoryBoard, MemoryConsoleUI>('X', 'O');
        }
        else if (choice == 2) {
            play<int, NumericalBoard, NumericalConsoleUI>(1, 2);
        }
        else {
            break;
        }
    }
    cout << "Goodbye!\n";
}