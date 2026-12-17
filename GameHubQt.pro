QT += core gui widgets

CONFIG += c++17

TARGET = GameHubQt
TEMPLATE = app

HEADERS += \
    BoardGame_Framework.h \
    ConnectFour.h \
    DiamondGame.h \
    FiveByFiveBoard.h \
    FourByFour.h \
    Infinity.h \
    MemoryGame.h \
    MisereGame.h \
    NumericalBoard.h \
    NumericalBoardUI.h \
    WordBoard.h \
    SUS.h \
    pyramid_game.h \
    SmartAI.h \
    GameHubWindow.h

SOURCES += \
    main_qt.cpp \
    GameHubWindow.cpp \
    ConnectFour.cpp \
    DiamondGame.cpp \
    FiveByFiveBoard.cpp \
    FourByFour.cpp \
    Infinity.cpp \
    MemoryGame.cpp \
    MisereGame.cpp \
    NumericalBoard.cpp \
    NumericalBoardUI.cpp \
    WordBoard.cpp \
    SUS.cpp \
    pyramid_game.cpp \
    SmartAI.cpp

# To run the console menu instead of Qt GUI, comment out main_qt.cpp and GameHubWindow.cpp above and uncomment below:
# SOURCES += main.cpp
