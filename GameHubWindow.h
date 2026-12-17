#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QInputDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QString>
#include <vector>
#include <memory>
#include <optional>

#include "BoardGame_Framework.h"
#include "ConnectFour.h"
#include "DiamondGame.h"
#include "FiveByFiveBoard.h"
#include "FourByFour.h"
#include "Infinity.h"
#include "MemoryGame.h"
#include "MisereGame.h"
#include "NumericalBoard.h"
#include "WordBoard.h"
#include "SUS.h"
#include "pyramid_game.h"
#include "SmartAI.h"

class GameHubWindow : public QMainWindow
{
    Q_OBJECT

private:
    QStackedWidget* stack;
    QWidget* menuPage;
    QWidget* gamePage;

    QLabel* titleLabel;
    QLabel* statusLabel;
    QLabel* hintLabel;
    QPushButton* p1TypeBtn;
    QPushButton* p2TypeBtn;
    QPushButton* newGameBtn;
    QPushButton* backBtn;
    QPushButton* loadDictBtn;

    QWidget* boardContainer;
    QGridLayout* boardLayout;
    std::vector<std::vector<QPushButton*>> cellButtons;

    int currentGameId = 0;
    int playerTypes[2] = { 0, 2 };
    int boardRows = 3;
    int boardCols = 3;

    std::optional<std::pair<int, int>> selectedOrigin;

    std::shared_ptr<bgf::Board<char>> charBoard;
    std::unique_ptr<bgf::GameEngine<char>> charEngine;

    std::shared_ptr<bgf::Board<int>> numBoard;
    std::unique_ptr<bgf::GameEngine<int>> numEngine;

    QTimer* aiTimer;

    void setupMenuPage();
    void setupGamePage();
    void rebuildGrid(int rows, int cols);
    void openGame(int gameId);
    void startNewMatch();
    void updateTypeButtons();
    void refreshBoardUI();
    void scheduleAITurn();
    bool isGameOver() const;
    bool isHumanTurn() const;

    std::shared_ptr<bgf::Player<char>> makeCharPlayer(int typeIdx, const std::string& name, char sym);
    std::shared_ptr<bgf::Player<int>> makeNumPlayer(int typeIdx, const std::string& name, int sym);

private slots:
    void onCellClicked(int r, int c);
    void onAITimerTimeout();
    void onTogglePlayer1();
    void onTogglePlayer2();
    void onLoadDictionary();

public:
    explicit GameHubWindow(QWidget* parent = nullptr);
};
