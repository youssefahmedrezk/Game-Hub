#include "GameHubWindow.h"
#include <QFile>
#include <QTextStream>

GameHubWindow::GameHubWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Game Hub");
    resize(660, 740);

    setStyleSheet(
        "QMainWindow { background-color: #141622; }"
        "QLabel { color: #f0f2f8; font-family: 'Segoe UI', Arial; }"
        "QPushButton { background-color: #25293e; color: #f0f2f8; border: 1px solid #3a4060; "
        "border-radius: 8px; padding: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #323854; border-color: #6c72cb; }"
        "QPushButton:pressed { background-color: #1d2030; }"
        "QPushButton:disabled { background-color: #191b28; color: #666b85; }"
    );

    stack = new QStackedWidget(this);
    setCentralWidget(stack);

    aiTimer = new QTimer(this);
    aiTimer->setSingleShot(true);
    connect(aiTimer, &QTimer::timeout, this, &GameHubWindow::onAITimerTimeout);

    setupMenuPage();
    setupGamePage();

    stack->addWidget(menuPage);
    stack->addWidget(gamePage);
    stack->setCurrentWidget(menuPage);

    if (!QFile::exists("dic.txt"))
    {
        QFile f("dic.txt");
        if (f.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            QTextStream out(&f);
            out << "CAT\nDOG\nBAT\nRAT\nSUN\nRUN\nFUN\nTOP\nPOT\nBOX\nFOX\n"
                << "CAR\nBAR\nJAR\nTAR\nWIN\nPIN\nTIN\nNET\nPET\nSET\nWET\n"
                << "ACE\nICE\nART\nARM\nANT\nAPE\nOAK\nOWL\nEAT\nTEA\nSEA\n";
            f.close();
        }
    }
    WordBoard::load_dictionary("dic.txt");
}

void GameHubWindow::setupMenuPage()
{
    menuPage = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(menuPage);
    layout->setContentsMargins(40, 30, 40, 30);
    layout->setSpacing(12);

    QLabel* header = new QLabel("GAME HUB", menuPage);
    header->setAlignment(Qt::AlignCenter);
    header->setStyleSheet("font-size: 30px; font-weight: bold; color: #8c9eff; margin-bottom: 10px;");
    layout->addWidget(header);

    struct GameItem
    {
        int id;
        QString label;
    };

    std::vector<GameItem> games = {
        { 1, "1. Memory Tic-Tac-Toe" },
        { 2, "2. Numerical Tic-Tac-Toe (P1 = odd, P2 = even)" },
        { 3, "3. Misere Tic-Tac-Toe (making 3 in a row loses)" },
        { 4, "4. Diamond Tic-Tac-Toe (line of 3 + line of 4)" },
        { 5, "5. Infinity Tic-Tac-Toe (oldest mark vanishes after 6 moves)" },
        { 6, "6. Connect Four (connect 4 in a row)" },
        { 7, "7. 5x5 Tic-Tac-Toe (most 3-in-a-row wins)" },
        { 8, "8. 4x4 Moving Tic-Tac-Toe (slide pieces to make 3)" },
        { 9, "9. Word Tic-Tac-Toe (form a valid 3-letter word)" },
        { 10, "10. SUS Game (score the most S-U-S sequences)" },
        { 11, "11. Pyramid Tic-Tac-Toe (3 in a row on a pyramid)" }
    };

    for (const auto& g : games)
    {
        QPushButton* btn = new QPushButton(g.label, menuPage);
        btn->setStyleSheet(
            "QPushButton { text-align: left; padding: 12px 18px; font-size: 15px; "
            "background-color: #1e2235; border: 1px solid #353b5c; border-radius: 10px; }"
            "QPushButton:hover { background-color: #2b314d; border-color: #7c8cff; }"
        );
        int id = g.id;
        connect(btn, &QPushButton::clicked, this, [this, id]() { openGame(id); });
        layout->addWidget(btn);
    }

    QPushButton* quitBtn = new QPushButton("0. Quit", menuPage);
    quitBtn->setStyleSheet(
        "QPushButton { background-color: #3a1f2b; border: 1px solid #7a354d; color: #ff9eb5; margin-top: 8px; }"
        "QPushButton:hover { background-color: #4f2838; }"
    );
    connect(quitBtn, &QPushButton::clicked, this, &QWidget::close);
    layout->addWidget(quitBtn);
}

void GameHubWindow::setupGamePage()
{
    gamePage = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(gamePage);
    mainLayout->setContentsMargins(24, 20, 24, 20);
    mainLayout->setSpacing(12);

    QHBoxLayout* topBar = new QHBoxLayout();
    backBtn = new QPushButton("<- Menu", gamePage);
    backBtn->setFixedWidth(110);
    connect(backBtn, &QPushButton::clicked, this, [this]()
    {
        aiTimer->stop();
        stack->setCurrentWidget(menuPage);
    });

    titleLabel = new QLabel("Game Title", gamePage);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #8c9eff;");

    newGameBtn = new QPushButton("New Game", gamePage);
    newGameBtn->setFixedWidth(120);
    newGameBtn->setStyleSheet("QPushButton { background-color: #264653; border-color: #2a9d8f; color: #e9f5f3; }");
    connect(newGameBtn, &QPushButton::clicked, this, &GameHubWindow::startNewMatch);

    topBar->addWidget(backBtn);
    topBar->addWidget(titleLabel, 1);
    topBar->addWidget(newGameBtn);
    mainLayout->addLayout(topBar);

    QHBoxLayout* playerBar = new QHBoxLayout();
    p1TypeBtn = new QPushButton("P1: Human", gamePage);
    p2TypeBtn = new QPushButton("P2: Smart AI", gamePage);
    connect(p1TypeBtn, &QPushButton::clicked, this, &GameHubWindow::onTogglePlayer1);
    connect(p2TypeBtn, &QPushButton::clicked, this, &GameHubWindow::onTogglePlayer2);

    loadDictBtn = new QPushButton("Load dic.txt", gamePage);
    loadDictBtn->setFixedWidth(120);
    loadDictBtn->hide();
    connect(loadDictBtn, &QPushButton::clicked, this, &GameHubWindow::onLoadDictionary);

    playerBar->addWidget(p1TypeBtn, 1);
    playerBar->addWidget(p2TypeBtn, 1);
    playerBar->addWidget(loadDictBtn);
    mainLayout->addLayout(playerBar);

    statusLabel = new QLabel("Turn", gamePage);
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #ffd166;");
    mainLayout->addWidget(statusLabel);

    hintLabel = new QLabel("", gamePage);
    hintLabel->setAlignment(Qt::AlignCenter);
    hintLabel->setStyleSheet("font-size: 13px; color: #a0a8c8;");
    mainLayout->addWidget(hintLabel);

    boardContainer = new QWidget(gamePage);
    boardLayout = new QGridLayout(boardContainer);
    boardLayout->setSpacing(6);
    boardLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->addWidget(boardContainer, 1);
}

void GameHubWindow::rebuildGrid(int rows, int cols)
{
    boardRows = rows;
    boardCols = cols;

    QLayoutItem* item;
    while ((item = boardLayout->takeAt(0)) != nullptr)
    {
        if (item->widget())
        {
            delete item->widget();
        }
        delete item;
    }

    cellButtons.assign(rows, std::vector<QPushButton*>(cols, nullptr));

    int btnSize = 85;
    if (rows >= 6 || cols >= 6)
    {
        btnSize = 62;
    }
    else if (rows == 5)
    {
        btnSize = 72;
    }

    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            QPushButton* btn = new QPushButton("", boardContainer);
            btn->setMinimumSize(btnSize, btnSize);
            btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            connect(btn, &QPushButton::clicked, this, [this, r, c]() { onCellClicked(r, c); });
            boardLayout->addWidget(btn, r, c);
            cellButtons[r][c] = btn;
        }
    }
}

void GameHubWindow::updateTypeButtons()
{
    const char* names[3] = { "Human", "Random Computer", "Smart AI" };
    QString p1Prefix = (currentGameId == 2) ? "Player 1 (Odd): " : (currentGameId == 10 ? "Player S: " : "Player X: ");
    QString p2Prefix = (currentGameId == 2) ? "Player 2 (Even): " : (currentGameId == 10 ? "Player U: " : "Player O: ");
    p1TypeBtn->setText(p1Prefix + names[playerTypes[0]]);
    p2TypeBtn->setText(p2Prefix + names[playerTypes[1]]);
}

std::shared_ptr<bgf::Player<char>> GameHubWindow::makeCharPlayer(int typeIdx, const std::string& name, char sym)
{
    if (typeIdx == 1)
    {
        return std::make_shared<SafeRandomCharPlayer>(name, sym);
    }
    if (typeIdx == 2)
    {
        switch (currentGameId)
        {
        case 1: return std::make_shared<MemoryMinimaxPlayer>(name, sym);
        case 3: return std::make_shared<MiserePlayer>(name, sym);
        case 4: return std::make_shared<DiamondPlayer>(name, sym);
        case 5: return std::make_shared<InfinityMinimaxPlayer>(name, sym);
        case 6: return std::make_shared<ConnectFourMinimaxPlayer>(name, sym);
        case 7: return std::make_shared<FiveByFiveMinimaxPlayer>(name, sym);
        case 8: return std::make_shared<SafeFourByFourAIPlayer>(name, sym);
        case 9: return std::make_shared<WordMinimaxPlayer>(name, sym);
        case 10: return std::make_shared<SUSMinimaxPlayer>(name, sym);
        case 11: return std::make_shared<PyramidMinimaxPlayer>(name, sym);
        default: break;
        }
    }
    return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
}

std::shared_ptr<bgf::Player<int>> GameHubWindow::makeNumPlayer(int typeIdx, const std::string& name, int sym)
{
    if (typeIdx == 1)
    {
        return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
    }
    if (typeIdx == 2)
    {
        return std::make_shared<NumericalMinimaxPlayer>(name, sym);
    }
    return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
}

void GameHubWindow::openGame(int gameId)
{
    currentGameId = gameId;
    loadDictBtn->setVisible(gameId == 9);

    switch (gameId)
    {
    case 1:
        titleLabel->setText("Memory Tic-Tac-Toe");
        hintLabel->setText("Marks hide as '?' after placement. Remember where you played!");
        rebuildGrid(3, 3);
        break;
    case 2:
        titleLabel->setText("Numerical Tic-Tac-Toe");
        hintLabel->setText("P1 places odd (1,3,5,7,9), P2 places even (2,4,6,8). Sum 15 to win!");
        rebuildGrid(3, 3);
        break;
    case 3:
        titleLabel->setText("Misere Tic-Tac-Toe");
        hintLabel->setText("Avoid making 3 in a row — completing a line loses!");
        rebuildGrid(3, 3);
        break;
    case 4:
        titleLabel->setText("Diamond Tic-Tac-Toe");
        hintLabel->setText("Complete a line of 3 AND a line of 4 simultaneously to win!");
        rebuildGrid(7, 7);
        break;
    case 5:
        titleLabel->setText("Infinity Tic-Tac-Toe");
        hintLabel->setText("Lowercase x/o marks will disappear on the next move.");
        rebuildGrid(3, 3);
        break;
    case 6:
        titleLabel->setText("Connect Four");
        hintLabel->setText("Click any column to drop your piece.");
        rebuildGrid(6, 7);
        break;
    case 7:
        titleLabel->setText("5x5 Tic-Tac-Toe");
        hintLabel->setText("Play 24 moves. Most 3-in-a-row sequences wins!");
        rebuildGrid(5, 5);
        break;
    case 8:
        titleLabel->setText("4x4 Moving Tic-Tac-Toe");
        hintLabel->setText("Click one of your pieces, then click an adjacent empty cell.");
        rebuildGrid(4, 4);
        break;
    case 9:
        titleLabel->setText("Word Tic-Tac-Toe");
        hintLabel->setText("Click a cell and enter a letter (A-Z) to form a 3-letter word.");
        rebuildGrid(3, 3);
        break;
    case 10:
        titleLabel->setText("SUS Game");
        hintLabel->setText("Form S-U-S lines to score points! Most points when board is full wins.");
        rebuildGrid(3, 3);
        break;
    case 11:
        titleLabel->setText("Pyramid Tic-Tac-Toe");
        hintLabel->setText("Complete 3 in a row horizontally, vertically, or diagonally on the pyramid.");
        rebuildGrid(3, 5);
        break;
    }

    startNewMatch();
    stack->setCurrentWidget(gamePage);
}

void GameHubWindow::startNewMatch()
{
    aiTimer->stop();
    selectedOrigin.reset();
    charEngine.reset();
    charBoard.reset();
    numEngine.reset();
    numBoard.reset();

    if (currentGameId == 2)
    {
        numBoard = std::make_shared<NumericalBoard>();
        std::array<std::shared_ptr<bgf::Player<int>>, 2> players = {
            makeNumPlayer(playerTypes[0], "Player 1", 1),
            makeNumPlayer(playerTypes[1], "Player 2", 2)
        };
        numEngine = std::make_unique<bgf::GameEngine<int>>(numBoard, players, nullptr);
    }
    else
    {
        switch (currentGameId)
        {
        case 1: charBoard = std::make_shared<MemoryBoard>(); break;
        case 3: charBoard = std::make_shared<MisereBoard>(); break;
        case 4: charBoard = std::make_shared<DiamondBoard>(); break;
        case 5: charBoard = std::make_shared<InfinityBoard>(); break;
        case 6: charBoard = std::make_shared<ConnectFourBoard>(); break;
        case 7: charBoard = std::make_shared<FiveByFiveBoard>(); break;
        case 8: charBoard = std::make_shared<FourByFourBoard>(); break;
        case 9: charBoard = std::make_shared<WordBoard>(); break;
        case 10: charBoard = std::make_shared<SUSBoard>(); break;
        case 11: charBoard = std::make_shared<PyramidBoard>(); break;
        default: break;
        }
        std::string n1 = (currentGameId == 10) ? "Player S" : "Player X";
        std::string n2 = (currentGameId == 10) ? "Player U" : "Player O";
        char s1 = (currentGameId == 10) ? 'S' : (currentGameId == 11 ? 'x' : 'X');
        char s2 = (currentGameId == 10) ? 'U' : (currentGameId == 11 ? 'o' : 'O');
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players = {
            makeCharPlayer(playerTypes[0], n1, s1),
            makeCharPlayer(playerTypes[1], n2, s2)
        };
        charEngine = std::make_unique<bgf::GameEngine<char>>(charBoard, players, nullptr);
    }

    updateTypeButtons();
    refreshBoardUI();
    scheduleAITurn();
}

bool GameHubWindow::isGameOver() const
{
    if (currentGameId == 2)
    {
        return numEngine && numEngine->get_status() != bgf::GameStatus::IN_PROGRESS;
    }
    return charEngine && charEngine->get_status() != bgf::GameStatus::IN_PROGRESS;
}

bool GameHubWindow::isHumanTurn() const
{
    if (isGameOver())
    {
        return false;
    }
    if (currentGameId == 2)
    {
        return numEngine && numEngine->get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }
    return charEngine && charEngine->get_current_player().get_type() == bgf::PlayerType::HUMAN;
}

void GameHubWindow::scheduleAITurn()
{
    if (!isGameOver() && !isHumanTurn())
    {
        aiTimer->start(350);
    }
}

void GameHubWindow::refreshBoardUI()
{
    bool over = isGameOver();
    bool human = isHumanTurn();

    if (currentGameId == 2 && numEngine)
    {
        const auto& mat = numEngine->get_board().get_display_matrix();
        for (int r = 0; r < 3; ++r)
        {
            for (int c = 0; c < 3; ++c)
            {
                int val = mat[r][c];
                QPushButton* btn = cellButtons[r][c];
                btn->setText(val == 0 ? "" : QString::number(val));
                btn->setEnabled(human && val == 0);
                if (val == 0)
                {
                    btn->setStyleSheet("QPushButton { font-size: 24px; background-color: #1f2438; }");
                }
                else if (val % 2 == 1)
                {
                    btn->setStyleSheet("QPushButton { font-size: 26px; color: #ff6b6b; background-color: #252b42; }");
                }
                else
                {
                    btn->setStyleSheet("QPushButton { font-size: 26px; color: #4ecdc4; background-color: #252b42; }");
                }
            }
        }

        if (over)
        {
            QString msg = QString::fromStdString(numEngine->get_status_message());
            statusLabel->setText(msg);
            QMessageBox::information(this, "Game Over", msg);
        }
        else
        {
            const auto& p = numEngine->get_current_player();
            QString parity = (p.get_symbol() % 2 == 1) ? "Odd" : "Even";
            QString txt = QString::fromStdString(p.get_name()) + " (" + parity + ")";
            if (!human)
            {
                txt += " - Thinking...";
            }
            statusLabel->setText(txt);
        }
        return;
    }

    if (!charEngine)
    {
        return;
    }

    const auto& mat = charEngine->get_board().get_display_matrix();
    for (int r = 0; r < boardRows; ++r)
    {
        for (int c = 0; c < boardCols; ++c)
        {
            char ch = mat[r][c];
            QPushButton* btn = cellButtons[r][c];

            if ((currentGameId == 4 && !DiamondBoard::is_playable(r, c)) ||
                (currentGameId == 11 && ch == '#'))
            {
                btn->setText("");
                btn->setEnabled(false);
                btn->setStyleSheet("QPushButton { background-color: transparent; border: none; }");
                continue;
            }

            QString disp = (ch == ' ') ? "" : QString(QChar(ch));
            btn->setText(disp);

            bool isSelected = selectedOrigin.has_value() &&
                              selectedOrigin->first == r &&
                              selectedOrigin->second == c;

            QString color = "#f0f2f8";
            if (ch == 'X' || ch == 'x' || ch == 'S')
            {
                color = "#ff6b6b";
            }
            else if (ch == 'O' || ch == 'o' || ch == 'U')
            {
                color = "#ffd166";
            }
            else if (ch == '?')
            {
                color = "#8c9eff";
            }

            QString bg = (currentGameId == 6) ? "#1b3b82" : "#1f2438";
            QString border = isSelected ? "2px solid #00f5d4" : "1px solid #3a4060";
            QString radius = (currentGameId == 6) ? "28px" : "8px";

            btn->setStyleSheet(QString(
                "QPushButton { font-size: 24px; font-weight: bold; color: %1; "
                "background-color: %2; border: %3; border-radius: %4; }"
                "QPushButton:hover { background-color: #2d3452; }"
            ).arg(color, bg, border, radius));

            btn->setEnabled(human);
        }
    }

    if (over)
    {
        QString msg = QString::fromStdString(charEngine->get_status_message());
        statusLabel->setText(msg);
        QMessageBox::information(this, "Game Over", msg);
    }
    else
    {
        const auto& p = charEngine->get_current_player();
        QString txt = QString::fromStdString(p.get_name()) + " (" + QChar(p.get_symbol()) + ")";
        if (currentGameId == 10)
        {
            auto sus = std::dynamic_pointer_cast<SUSBoard>(charBoard);
            if (sus)
            {
                txt += QString("  |  S: %1  U: %2").arg(sus->get_score('S')).arg(sus->get_score('U'));
            }
        }
        if (!human)
        {
            txt += " - Thinking...";
        }
        statusLabel->setText(txt);
    }
}

void GameHubWindow::onCellClicked(int r, int c)
{
    if (!isHumanTurn())
    {
        return;
    }

    if (currentGameId == 2 && numEngine)
    {
        int parity = numEngine->get_current_player().get_symbol() % 2;
        QStringList choices;
        const auto& mat = numEngine->get_board().get_board_matrix();
        bool used[10] = { false };
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                if (mat[i][j] >= 1 && mat[i][j] <= 9)
                {
                    used[mat[i][j]] = true;
                }
            }
        }
        for (int n = 1; n <= 9; ++n)
        {
            if (!used[n] && (n % 2 == parity))
            {
                choices << QString::number(n);
            }
        }
        if (choices.isEmpty())
        {
            return;
        }
        bool ok = false;
        QString picked = QInputDialog::getItem(this, "Pick Number", "Choose your number:", choices, 0, false, &ok);
        if (!ok)
        {
            return;
        }
        if (numEngine->submit_move(bgf::Move<int>(r, c, picked.toInt())))
        {
            refreshBoardUI();
            scheduleAITurn();
        }
        return;
    }

    if (!charEngine)
    {
        return;
    }

    char sym = charEngine->get_current_player().get_symbol();

    if (currentGameId == 8)
    {
        const auto& mat = charEngine->get_board().get_board_matrix();
        if (mat[r][c] == sym)
        {
            selectedOrigin = std::make_pair(r, c);
            refreshBoardUI();
            return;
        }
        if (selectedOrigin.has_value())
        {
            bgf::Move<char> mv(r, c, sym, selectedOrigin->first, selectedOrigin->second);
            if (charEngine->submit_move(mv))
            {
                selectedOrigin.reset();
                refreshBoardUI();
                scheduleAITurn();
            }
            else
            {
                statusLabel->setText("Invalid move! Pick an adjacent empty cell.");
            }
        }
        return;
    }

    if (currentGameId == 9)
    {
        bool ok = false;
        QString text = QInputDialog::getText(this, "Enter Letter", "Enter a single letter (A-Z):", QLineEdit::Normal, "", &ok);
        if (!ok || text.trimmed().isEmpty())
        {
            return;
        }
        QChar ch = text.trimmed().at(0).toUpper();
        if (!ch.isLetter())
        {
            statusLabel->setText("Please enter a valid letter A-Z.");
            return;
        }
        if (charEngine->submit_move(bgf::Move<char>(r, c, ch.toLatin1())))
        {
            refreshBoardUI();
            scheduleAITurn();
        }
        return;
    }

    if (charEngine->submit_move(bgf::Move<char>(r, c, sym)))
    {
        refreshBoardUI();
        scheduleAITurn();
    }
}

void GameHubWindow::onAITimerTimeout()
{
    if (isGameOver() || isHumanTurn())
    {
        return;
    }

    bool moved = false;
    if (currentGameId == 2 && numEngine)
    {
        moved = numEngine->step_ai();
    }
    else if (charEngine)
    {
        moved = charEngine->step_ai();
    }

    if (moved)
    {
        refreshBoardUI();
        scheduleAITurn();
    }
}

void GameHubWindow::onTogglePlayer1()
{
    bool hasMoves = (currentGameId == 2)
        ? (numEngine && numEngine->get_board().get_n_moves() > 0)
        : (charEngine && charEngine->get_board().get_n_moves() > 0);
    if (hasMoves && !isGameOver())
    {
        auto reply = QMessageBox::question(
            this, "Restart Match?",
            "Changing player type will restart the current match. Continue?",
            QMessageBox::Yes | QMessageBox::No
        );
        if (reply != QMessageBox::Yes)
        {
            return;
        }
    }
    playerTypes[0] = (playerTypes[0] + 1) % 3;
    startNewMatch();
}

void GameHubWindow::onTogglePlayer2()
{
    bool hasMoves = (currentGameId == 2)
        ? (numEngine && numEngine->get_board().get_n_moves() > 0)
        : (charEngine && charEngine->get_board().get_n_moves() > 0);
    if (hasMoves && !isGameOver())
    {
        auto reply = QMessageBox::question(
            this, "Restart Match?",
            "Changing player type will restart the current match. Continue?",
            QMessageBox::Yes | QMessageBox::No
        );
        if (reply != QMessageBox::Yes)
        {
            return;
        }
    }
    playerTypes[1] = (playerTypes[1] + 1) % 3;
    startNewMatch();
}

void GameHubWindow::onLoadDictionary()
{
    QString path = QFileDialog::getOpenFileName(this, "Select Dictionary File", "", "Text Files (*.txt);;All Files (*)");
    if (!path.isEmpty())
    {
        if (WordBoard::load_dictionary(path.toStdString()))
        {
            QMessageBox::information(this, "Dictionary", "Dictionary loaded successfully!");
        }
        else
        {
            QMessageBox::warning(this, "Dictionary", "Failed to load dictionary file.");
        }
    }
}
