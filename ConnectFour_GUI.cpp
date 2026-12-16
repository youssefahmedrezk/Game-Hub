// Connect Four - Colorful Win32 GUI
// Uses ConnectFourBoard / ConnectFourMinimaxPlayer and bgf::GameEngine (UI = nullptr).
// Build as a Windows Application (Linker > System > SubSystem = Windows).
// Do NOT put this file in the same project as the console main().
// The project must also contain ConnectFour.h/.cpp, ConnectFourAI.h/.cpp and BoardGame_Framework.h.

#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "ConnectFour.h"
#include "ConnectFourAI.h"

// ---------- Colors ----------
const COLORREF COL_BG         = RGB(14, 20, 40);    // window background
const COLORREF COL_BOARD      = RGB(28, 66, 168);   // blue board
const COLORREF COL_HOLE       = RGB(14, 20, 40);    // empty hole
const COLORREF COL_X          = RGB(235, 64, 82);   // red
const COLORREF COL_O          = RGB(255, 205, 50);  // yellow
const COLORREF COL_BTN        = RGB(255, 140, 66);
const COLORREF COL_BTN_PRESS  = RGB(220, 105, 35);
const COLORREF COL_TYPE       = RGB(46, 168, 140);
const COLORREF COL_TYPE_PRESS = RGB(32, 130, 108);
const COLORREF COL_TITLE      = RGB(255, 214, 90);
const COLORREF COL_WHITE      = RGB(240, 240, 255);

// ---------- Layout ----------
const int ROWS = 6;
const int COLS = 7;
const int CELL = 70;
const int BOARD_X = 20;
const int BOARD_Y = 184;
const int CLIENT_W = 530;
const int CLIENT_H = 624;

// ---------- Control IDs ----------
const int ID_NEW   = 1;
const int ID_TYPE0 = 2;     // player X type
const int ID_TYPE1 = 3;     // player O type
const int ID_CELL0 = 100;   // 100..141
const UINT_PTR TIMER_AI = 1;

// ---------- Globals ----------
HWND g_cells[ROWS][COLS];
HWND g_typeBtn[2];
HWND g_statusText;
HWND g_titleText;
HFONT g_smallFont, g_titleFont, g_btnFont;
HBRUSH g_bgBrush, g_boardBrush;

std::shared_ptr<ConnectFourBoard> g_board;
std::unique_ptr<bgf::GameEngine<char>> g_game;

int g_type[2] = { 0, 2 };   // 0 = Human, 1 = Random, 2 = Smart AI  (X = human, O = smart AI by default)
const char* TYPE_NAMES[3] = { "Human", "Random", "Smart AI" };

// ---------- Helpers ----------
bool IsGameOver()
{
    return g_game && g_game->get_status() != bgf::GameStatus::IN_PROGRESS;
}

bool IsHumanTurn()
{
    return g_game && !IsGameOver() &&
        g_game->get_current_player().get_type() == bgf::PlayerType::HUMAN;
}

COLORREF StatusColor()
{
    if (!g_game) return COL_WHITE;
    if (IsGameOver()) return COL_TITLE;
    return g_game->get_current_player().get_symbol() == 'X' ? COL_X : COL_O;
}

std::shared_ptr<bgf::Player<char>> MakePlayer(int type, const std::string& name, char sym)
{
    switch (type)
    {
    case 1:  return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
    case 2:  return std::make_shared<ConnectFourMinimaxPlayer>(name, sym);
    default: return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    }
}

void UpdateTypeButtons()
{
    for (int i = 0; i < 2; ++i)
    {
        std::string t = std::string(i == 0 ? "X: " : "O: ") + TYPE_NAMES[g_type[i]];
        SetWindowTextA(g_typeBtn[i], t.c_str());
        InvalidateRect(g_typeBtn[i], nullptr, TRUE);
    }
}

// Start the computer's turn after a short delay so the move is visible
void ScheduleAI(HWND hwnd)
{
    if (g_game && !IsGameOver() && !IsHumanTurn())
        SetTimer(hwnd, TIMER_AI, 450, nullptr);
}

// ---------- Refresh the screen from the framework ----------
void UpdateScreen(HWND hwnd)
{
    const bool over = IsGameOver();
    const bool humanTurn = IsHumanTurn();
    const auto& matrix = g_game->get_board().get_board_matrix();

    for (int r = 0; r < ROWS; ++r)
    {
        for (int c = 0; c < COLS; ++c)
        {
            char label[2] = { matrix[r][c], '\0' };
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], humanTurn);
            InvalidateRect(g_cells[r][c], nullptr, TRUE);
        }
    }

    if (over)
    {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        InvalidateRect(g_statusText, nullptr, TRUE);
        UpdateWindow(hwnd);
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
    }
    else
    {
        const auto& p = g_game->get_current_player();
        std::string turn = "Turn: " + p.get_name() + " (" + p.get_symbol() + ")";
        if (!humanTurn) turn += "  thinking...";
        SetWindowTextA(g_statusText, turn.c_str());
        InvalidateRect(g_statusText, nullptr, TRUE);
    }
}

// ---------- Start a new game ----------
void StartGame(HWND hwnd)
{
    KillTimer(hwnd, TIMER_AI);

    g_board = std::make_shared<ConnectFourBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = {
        MakePlayer(g_type[0], "Player X", 'X'),
        MakePlayer(g_type[1], "Player O", 'O')
    };

    g_game = std::make_unique<bgf::GameEngine<char>>(g_board, players, nullptr);
    UpdateTypeButtons();
    UpdateScreen(hwnd);
    ScheduleAI(hwnd);
}

// ---------- Custom drawing of the buttons ----------
void DrawButton(const DRAWITEMSTRUCT* dis)
{
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    const int id = (int)dis->CtlID;
    const bool isCell = (id >= ID_CELL0 && id < ID_CELL0 + ROWS * COLS);

    char text[32] = {};
    GetWindowTextA(dis->hwndItem, text, 32);

    if (isCell)
    {
        // Blue square with a round hole (empty / red / yellow)
        FillRect(hdc, &rc, g_boardBrush);

        COLORREF color = COL_HOLE;
        if (text[0] == 'X')      color = COL_X;
        else if (text[0] == 'O') color = COL_O;

        HBRUSH brush = CreateSolidBrush(color);
        HGDIOBJ oldBrush = SelectObject(hdc, brush);
        HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
        Ellipse(hdc, rc.left + 7, rc.top + 7, rc.right - 7, rc.bottom - 7);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        return;
    }

    FillRect(hdc, &rc, g_bgBrush);

    COLORREF fill, border;
    if (id == ID_NEW)
    {
        fill = pressed ? COL_BTN_PRESS : COL_BTN;
        border = COL_TITLE;
    }
    else
    {
        fill = pressed ? COL_TYPE_PRESS : COL_TYPE;
        border = COL_WHITE;
    }

    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 2, border);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, rc.left + 2, rc.top + 2, rc.right - 2, rc.bottom - 2, 20, 20);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, id == ID_NEW ? RGB(40, 20, 10) : COL_WHITE);
    HGDIOBJ oldFont = SelectObject(hdc, g_btnFont);
    DrawTextA(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

// ---------- Window procedure ----------
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        g_titleFont = CreateFontA(34, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_smallFont = CreateFontA(20, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_btnFont = CreateFontA(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        // Title
        g_titleText = CreateWindowA("STATIC", "CONNECT  FOUR",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            10, 12, CLIENT_W - 20, 44, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_titleText, WM_SETFONT, (WPARAM)g_titleFont, TRUE);

        // New Game button
        CreateWindowA("BUTTON", "NEW GAME", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            20, 62, CLIENT_W - 40, 40, hwnd, (HMENU)(INT_PTR)ID_NEW, nullptr, nullptr);

        // Player type buttons (click to cycle Human / Random / Smart AI)
        g_typeBtn[0] = CreateWindowA("BUTTON", "", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            20, 110, 240, 34, hwnd, (HMENU)(INT_PTR)ID_TYPE0, nullptr, nullptr);
        g_typeBtn[1] = CreateWindowA("BUTTON", "", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            270, 110, 240, 34, hwnd, (HMENU)(INT_PTR)ID_TYPE1, nullptr, nullptr);

        // Status line
        g_statusText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            10, 150, CLIENT_W - 20, 28, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_smallFont, TRUE);

        // 6x7 grid (IDs 100..141), owner-draw. Clicking any cell plays its column.
        for (int r = 0; r < ROWS; ++r)
        {
            for (int c = 0; c < COLS; ++c)
            {
                int id = ID_CELL0 + (r * COLS + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ",
                    WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
                    BOARD_X + c * CELL, BOARD_Y + r * CELL, CELL, CELL,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
            }
        }

        StartGame(hwnd);
        return 0;
    }

    case WM_DRAWITEM:
    {
        const DRAWITEMSTRUCT* dis = (const DRAWITEMSTRUCT*)lParam;
        if (dis->CtlType == ODT_BUTTON)
        {
            DrawButton(dis);
            return TRUE;
        }
        break;
    }

    case WM_CTLCOLORSTATIC:
    {
        HDC hdc = (HDC)wParam;
        HWND ctl = (HWND)lParam;
        SetBkColor(hdc, COL_BG);
        if (ctl == g_titleText) SetTextColor(hdc, COL_TITLE);
        else                    SetTextColor(hdc, StatusColor());
        return (LRESULT)g_bgBrush;
    }

    case WM_TIMER:
    {
        if (wParam == TIMER_AI)
        {
            KillTimer(hwnd, TIMER_AI);
            if (g_game && g_game->step_ai())
            {
                UpdateScreen(hwnd);
                ScheduleAI(hwnd);
            }
        }
        return 0;
    }

    case WM_COMMAND:
    {
        int id = LOWORD(wParam);

        if (id == ID_NEW)
        {
            StartGame(hwnd);
        }
        else if (id == ID_TYPE0 || id == ID_TYPE1)
        {
            int i = id - ID_TYPE0;
            g_type[i] = (g_type[i] + 1) % 3;
            StartGame(hwnd);   // new setup -> fresh game
        }
        else if (id >= ID_CELL0 && id < ID_CELL0 + ROWS * COLS)
        {
            if (!IsHumanTurn()) return 0;

            int col = (id - ID_CELL0) % COLS;
            char sym = g_game->get_current_player().get_symbol();

            // Full column -> submit_move returns false and nothing happens
            if (g_game->submit_move(bgf::Move<char>(0, col, sym)))
            {
                UpdateScreen(hwnd);
                ScheduleAI(hwnd);
            }
        }
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_AI);
        DeleteObject(g_smallFont);
        DeleteObject(g_titleFont);
        DeleteObject(g_btnFont);
        DeleteObject(g_bgBrush);
        DeleteObject(g_boardBrush);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ---------- Entry point ----------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    g_bgBrush = CreateSolidBrush(COL_BG);
    g_boardBrush = CreateSolidBrush(COL_BOARD);

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "ConnectFourWindow";
    wc.hbrBackground = g_bgBrush;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
    RECT rc = { 0, 0, CLIENT_W, CLIENT_H };
    AdjustWindowRect(&rc, style, FALSE);

    HWND hwnd = CreateWindowA("ConnectFourWindow", "Connect Four", style,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
