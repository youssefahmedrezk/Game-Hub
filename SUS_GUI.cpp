// SUS Game - Colorful Win32 GUI
// Uses SUSBoard / SUSMinimaxPlayer from SUS.h and bgf::GameEngine (UI = nullptr).
// Build as a Windows Application (Linker > System > SubSystem = Windows).
// Do NOT put this file in the same project as the console main().
// The project must also contain SUS.h, SUS.cpp and BoardGame_Framework.h.

#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "SUS.h"   // change the path if your header lives elsewhere

// ---------- Colors ----------
const COLORREF COL_BG         = RGB(18, 24, 44);    // deep navy background
const COLORREF COL_CELL       = RGB(36, 48, 88);    // cell
const COLORREF COL_CELL_PRESS = RGB(62, 80, 140);   // cell while pressed
const COLORREF COL_CELL_OFF   = RGB(28, 36, 68);    // cell when not clickable
const COLORREF COL_BORDER     = RGB(98, 130, 230);
const COLORREF COL_BTN        = RGB(255, 140, 66);  // New Game button
const COLORREF COL_BTN_PRESS  = RGB(220, 105, 35);
const COLORREF COL_TYPE       = RGB(46, 168, 140);  // player type buttons
const COLORREF COL_TYPE_PRESS = RGB(32, 130, 108);
const COLORREF COL_TITLE      = RGB(255, 214, 90);  // gold
const COLORREF COL_S          = RGB(255, 99, 146);  // pink
const COLORREF COL_U          = RGB(76, 217, 230);  // cyan
const COLORREF COL_WHITE      = RGB(240, 240, 255);

// ---------- Control IDs ----------
const int ID_NEW   = 1;
const int ID_TYPE0 = 2;     // player S type
const int ID_TYPE1 = 3;     // player U type
const int ID_CELL0 = 100;   // 100..108
const UINT_PTR TIMER_AI = 1;

// ---------- Globals ----------
HWND g_cells[3][3];
HWND g_typeBtn[2];
HWND g_statusText;
HWND g_scoreText;
HWND g_titleText;
HFONT g_bigFont, g_smallFont, g_titleFont, g_btnFont;
HBRUSH g_bgBrush;

std::shared_ptr<SUSBoard> g_board;
std::unique_ptr<bgf::GameEngine<char>> g_game;

int g_type[2] = { 0, 2 };   // 0 = Human, 1 = Random, 2 = Smart AI  (S = human, U = smart AI by default)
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
    return g_game->get_current_player().get_symbol() == 'S' ? COL_S : COL_U;
}

std::shared_ptr<bgf::Player<char>> MakePlayer(int type, const std::string& name, char sym)
{
    switch (type)
    {
    case 1:  return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
    case 2:  return std::make_shared<SUSMinimaxPlayer>(name, sym);
    default: return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    }
}

void UpdateTypeButtons()
{
    for (int i = 0; i < 2; ++i)
    {
        std::string t = std::string(i == 0 ? "S: " : "U: ") + TYPE_NAMES[g_type[i]];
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

    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            char label[2] = { matrix[r][c], '\0' };
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], humanTurn && matrix[r][c] == ' ');
            InvalidateRect(g_cells[r][c], nullptr, TRUE);
        }
    }

    std::string score = "S: " + std::to_string(g_board->get_score('S')) +
                        "      U: " + std::to_string(g_board->get_score('U'));
    SetWindowTextA(g_scoreText, score.c_str());
    InvalidateRect(g_scoreText, nullptr, TRUE);

    if (over)
    {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        InvalidateRect(g_statusText, nullptr, TRUE);
        UpdateWindow(hwnd);
        std::string box = msg + "\n\n" + score;
        MessageBoxA(hwnd, box.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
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

    g_board = std::make_shared<SUSBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = {
        MakePlayer(g_type[0], "Player S", 'S'),
        MakePlayer(g_type[1], "Player U", 'U')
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
    const bool pressed  = (dis->itemState & ODS_SELECTED) != 0;
    const bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    const int id = (int)dis->CtlID;
    const bool isCell = (id >= ID_CELL0 && id <= ID_CELL0 + 8);

    FillRect(hdc, &rc, g_bgBrush);

    COLORREF fill, border;
    if (id == ID_NEW)
    {
        fill = pressed ? COL_BTN_PRESS : COL_BTN;
        border = COL_TITLE;
    }
    else if (!isCell)
    {
        fill = pressed ? COL_TYPE_PRESS : COL_TYPE;
        border = COL_WHITE;
    }
    else
    {
        fill = disabled ? COL_CELL_OFF : (pressed ? COL_CELL_PRESS : COL_CELL);
        border = COL_BORDER;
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

    char text[32] = {};
    GetWindowTextA(dis->hwndItem, text, 32);

    COLORREF textColor = COL_WHITE;
    if (isCell)
        textColor = (text[0] == 'S') ? COL_S : COL_U;
    else if (id == ID_NEW)
        textColor = RGB(40, 20, 10);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textColor);
    HGDIOBJ oldFont = SelectObject(hdc, isCell ? g_bigFont : g_btnFont);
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
        g_bigFont = CreateFontA(60, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        // Title
        g_titleText = CreateWindowA("STATIC", "S  U  S",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            10, 12, 330, 44, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_titleText, WM_SETFONT, (WPARAM)g_titleFont, TRUE);

        // New Game button
        CreateWindowA("BUTTON", "NEW GAME", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            20, 62, 310, 40, hwnd, (HMENU)(INT_PTR)ID_NEW, nullptr, nullptr);

        // Player type buttons (click to cycle Human / Random / Smart AI)
        g_typeBtn[0] = CreateWindowA("BUTTON", "", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            20, 110, 150, 34, hwnd, (HMENU)(INT_PTR)ID_TYPE0, nullptr, nullptr);
        g_typeBtn[1] = CreateWindowA("BUTTON", "", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            180, 110, 150, 34, hwnd, (HMENU)(INT_PTR)ID_TYPE1, nullptr, nullptr);

        // Score line
        g_scoreText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            10, 154, 330, 28, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_scoreText, WM_SETFONT, (WPARAM)g_smallFont, TRUE);

        // Status line
        g_statusText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            10, 186, 330, 28, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_smallFont, TRUE);

        // 3x3 grid (IDs 100..108), owner-draw
        for (int r = 0; r < 3; ++r)
        {
            for (int c = 0; c < 3; ++c)
            {
                int id = ID_CELL0 + (r * 3 + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ",
                    WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
                    20 + c * 105, 226 + r * 105, 100, 100,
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
        if (ctl == g_titleText)       SetTextColor(hdc, COL_TITLE);
        else if (ctl == g_scoreText)  SetTextColor(hdc, COL_WHITE);
        else                          SetTextColor(hdc, StatusColor());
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
        else if (id >= ID_CELL0 && id <= ID_CELL0 + 8)
        {
            if (!IsHumanTurn()) return 0;

            int row = (id - ID_CELL0) / 3;
            int col = (id - ID_CELL0) % 3;
            char sym = g_game->get_current_player().get_symbol();

            if (g_game->submit_move(bgf::Move<char>(row, col, sym)))
            {
                UpdateScreen(hwnd);
                ScheduleAI(hwnd);
            }
        }
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_AI);
        DeleteObject(g_bigFont);
        DeleteObject(g_smallFont);
        DeleteObject(g_titleFont);
        DeleteObject(g_btnFont);
        DeleteObject(g_bgBrush);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ---------- Entry point ----------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    g_bgBrush = CreateSolidBrush(COL_BG);

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "SUSWindow";
    wc.hbrBackground = g_bgBrush;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    // Client area: 350 x 550
    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
    RECT rc = { 0, 0, 350, 550 };
    AdjustWindowRect(&rc, style, FALSE);

    HWND hwnd = CreateWindowA("SUSWindow", "SUS Game", style,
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
