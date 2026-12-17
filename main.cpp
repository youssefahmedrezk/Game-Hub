#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include "BoardGame_Framework.h"
#include "ConnectFour.h"
#include "DiamondGame.h"
#include "FiveByFiveBoard.h"
#include "FourByFour.h"
#include "Infinity.h"
#include "MemoryGame.h"
#include "MisereGame.h"
#include "NumericalBoard.h"
#include "NumericalBoardUI.h"
#include "SmartAI.h"
#include "WordBoard.h"
#include "SUS.h"
#include "pyramid_game.h"
using namespace std;
using namespace bgf;

int ask(const string& question, int low, int high)
{
    int n;
    cout << question;
    while (!(cin >> n) || n < low || n > high)
    {
        if (cin.eof())
        {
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
using SmartFactory = function<shared_ptr<Player<T>>(const string&, T)>;

template <typename T>
shared_ptr<Player<T>> make_player(string name, T symbol, SmartFactory<T> smart)
{
    string question = name + " - 1 = Human, 2 = Random Computer, 3 = Smart AI: ";
    int type = ask(question, 1, 3);
    if (type == 1)
    {
        return make_shared<Player<T>>(name, symbol, PlayerType::HUMAN);
    }
    if (type == 3 && smart)
    {
        return smart(name, symbol);
    }
    if constexpr (is_same_v<T, char>)
    {
        return make_shared<SafeRandomCharPlayer>(name, symbol);
    }
    return make_shared<RandomPlayer<T>>(name, symbol);
}

template <typename T, typename BoardType, typename UIType>
void play(T symbol1, T symbol2, SmartFactory<T> smart)
{
    shared_ptr<Player<T>> p1 = make_player<T>("Player 1", symbol1, smart);
    shared_ptr<Player<T>> p2 = make_player<T>("Player 2", symbol2, smart);
    shared_ptr<BoardType> board = make_shared<BoardType>();
    shared_ptr<UIType> ui = make_shared<UIType>();
    GameEngine<T> game(board, { p1, p2 }, ui);
    game.run();
}

int main()
{
    if (!WordBoard::load_dictionary("dic.txt"))
    {
        ofstream fallback("dic.txt");
        if (fallback)
        {
            fallback << "CAT\nDOG\nBAT\nRAT\nSUN\nRUN\nFUN\nTOP\nPOT\nBOX\nFOX\n"
                     << "CAR\nBAR\nJAR\nTAR\nWIN\nPIN\nTIN\nNET\nPET\nSET\nWET\n"
                     << "ACE\nICE\nART\nARM\nANT\nAPE\nOAK\nOWL\nEAT\nTEA\nSEA\n";
            fallback.close();
            WordBoard::load_dictionary("dic.txt");
        }
    }
    while (true)
    {
        cout << "\nGAME HUB\n"
             << "1. Memory Tic-Tac-Toe\n"
             << "2. Numerical Tic-Tac-Toe (P1 = odd, P2 = even)\n"
             << "3. Misere Tic-Tac-Toe (making three in a row loses)\n"
             << "4. Diamond Tic-Tac-Toe (complete a line of 3 and a line of 4)\n"
             << "5. Infinity Tic-Tac-Toe (oldest move disappears after 6 moves)\n"
             << "6. Connect Four (connect 4 in a row)\n"
             << "7. 5x5 Tic-Tac-Toe (most 3-in-a-row wins)\n"
             << "8. 4x4 Moving Tic-Tac-Toe (move pieces to make 3 in a row)\n"
             << "9. Word Tic-Tac-Toe (form a valid 3-letter word)\n"
             << "10. SUS Game (score the most S-U-S sequences)\n"
             << "11. Pyramid Tic-Tac-Toe (3 in a row on a pyramid)\n"
             << "0. Quit\n";
        int choice = ask("Choose: ", 0, 11);
        if (choice == 1)
        {
            play<char, MemoryBoard, MemoryConsoleUI>('X', 'O',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<MemoryMinimaxPlayer>(n, s); });
        }
        else if (choice == 2)
        {
            play<int, NumericalBoard, NumericalConsoleUI>(1, 2,
                [](const string& n, int s) -> shared_ptr<Player<int>> { return make_shared<NumericalMinimaxPlayer>(n, s); });
        }
        else if (choice == 3)
        {
            play<char, MisereBoard, MisereConsoleUI>('X', 'O',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<MiserePlayer>(n, s); });
        }
        else if (choice == 4)
        {
            play<char, DiamondBoard, DiamondConsoleUI>('X', 'O',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<DiamondPlayer>(n, s); });
        }
        else if (choice == 5)
        {
            play<char, InfinityBoard, InfinityConsoleUI>('X', 'O',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<InfinityMinimaxPlayer>(n, s); });
        }
        else if (choice == 6)
        {
            play<char, ConnectFourBoard, ConnectFourConsoleUI>('X', 'O',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<ConnectFourMinimaxPlayer>(n, s); });
        }
        else if (choice == 7)
        {
            play<char, FiveByFiveBoard, FiveByFiveConsoleUI>('X', 'O',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<FiveByFiveMinimaxPlayer>(n, s); });
        }
        else if (choice == 8)
        {
            play<char, FourByFourBoard, FourByFourConsoleUI>('X', 'O',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<SafeFourByFourAIPlayer>(n, s); });
        }
        else if (choice == 9)
        {
            play<char, WordBoard, WordConsoleUI>('X', 'O',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<WordMinimaxPlayer>(n, s); });
        }
        else if (choice == 10)
        {
            play<char, SUSBoard, SUSConsoleUI>('S', 'U',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<SUSMinimaxPlayer>(n, s); });
        }
        else if (choice == 11)
        {
            play<char, PyramidBoard, PyramidConsoleUI>('x', 'o',
                [](const string& n, char s) -> shared_ptr<Player<char>> { return make_shared<PyramidMinimaxPlayer>(n, s); });
        }
        else
        {
            break;
        }
    }
    cout << "Goodbye!\n";
}
