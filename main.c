#include <windows.h>
#include <stdio.h>
#include <stdbool.h>
#include "stack.h"

#define ROWS 7
#define COLS 7
#define CELL_SIZE 64
#define MAZE_X 40
#define MAZE_Y 85

#define OPEN 0
#define WALL 1
#define PATH 2
#define DEAD_END 3

// 0 = Open Path, 1 = Wall
int maze[ROWS][COLS] = {
    {0, 0, 0, 1, 0, 0, 0},
    {1, 1, 0, 1, 0, 1, 0},
    {0, 0, 0, 0, 0, 1, 0},
    {0, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 0},
    {1, 1, 0, 0, 0, 1, 1},
    {0, 0, 0, 1, 0, 0, 0}
};

int state[ROWS][COLS];
bool visited[ROWS][COLS];

Cell startCell = {0, 0};
Cell exitCell  = {6, 6};
Cell spider    = {0, 0};

Stack pathStack;
int totalMoves = 0;
int deadEnds = 0;
bool escaped = false;
bool isPopAction = false;
char statusText[128] = "PUSH (0,0): Spider enters start cell A";

int dRow[] = {0, 1, 0, -1};
int dCol[] = {1, 0, -1, 0};

void resetGame() {
    initStack(&pathStack);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            state[r][c] = OPEN;
            visited[r][c] = false;
        }
    }
    totalMoves = 0;
    deadEnds = 0;
    escaped = false;
    isPopAction = false;
    spider = startCell;

    push(&pathStack, startCell);
    visited[startCell.row][startCell.col] = true;
    state[startCell.row][startCell.col] = PATH;
    snprintf(statusText, sizeof(statusText), "PUSH (0,0): Start at A");
}

void stepDFS() {
    if (escaped || isEmpty(&pathStack)) return;

    Cell current = peek(&pathStack);
    if (current.row == exitCell.row && current.col == exitCell.col) {
        escaped = true;
        isPopAction = false;
        snprintf(statusText, sizeof(statusText), "SUCCESS! Spider freed! (Press R to replay)");
        return;
    }

    bool moved = false;
    for (int i = 0; i < 4; i++) {
        int nr = current.row + dRow[i];
        int nc = current.col + dCol[i];

        if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS &&
            maze[nr][nc] == OPEN && !visited[nr][nc]) {

            Cell next = {nr, nc};
            push(&pathStack, next);
            visited[nr][nc] = true;
            state[nr][nc] = PATH;
            spider = next;
            totalMoves++;
            isPopAction = false;
            snprintf(statusText, sizeof(statusText), "PUSH (%d,%d): Moving forward", nr, nc);
            moved = true;
            break;
        }
    }

    if (!moved) {
        Cell popped = pop(&pathStack);
        state[popped.row][popped.col] = DEAD_END;
        deadEnds++;
        totalMoves++;
        isPopAction = true;
        spider = isEmpty(&pathStack) ? popped : peek(&pathStack);
        snprintf(statusText, sizeof(statusText), "POP (%d,%d): Dead end!", popped.row, popped.col);
    }
}

void drawSpider(HDC hdc, int cx, int cy) {
    HBRUSH bodyBrush = CreateSolidBrush(RGB(35, 35, 45));
    HPEN legPen = CreatePen(PS_SOLID, 2, RGB(35, 35, 45));
    HBRUSH oldBrush = SelectObject(hdc, bodyBrush);
    HPEN oldPen = SelectObject(hdc, legPen);

    // 8 Spider legs
    int offsets[4][2] = {{-18, -12}, {-20, -4}, {-20, 4}, {-18, 12}};
    for (int i = 0; i < 4; i++) {
        MoveToEx(hdc, cx, cy, NULL);
        LineTo(hdc, cx + offsets[i][0], cy + offsets[i][1]);
        MoveToEx(hdc, cx, cy, NULL);
        LineTo(hdc, cx - offsets[i][0], cy + offsets[i][1]);
    }

    // Spider body
    Ellipse(hdc, cx - 12, cy - 12, cx + 12, cy + 12);

    // Eyes
    HBRUSH whiteBrush = CreateSolidBrush(RGB(255, 255, 255));
    SelectObject(hdc, whiteBrush);
    Ellipse(hdc, cx - 6, cy - 5, cx - 1, cy);
    Ellipse(hdc, cx + 1, cy - 5, cx + 6, cy);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(bodyBrush);
    DeleteObject(whiteBrush);
    DeleteObject(legPen);
}

void drawScene(HDC hdc, RECT *clientRect) {
    // Background (Mint green frame like screenshot)
    HBRUSH bgBrush = CreateSolidBrush(RGB(115, 225, 160));
    FillRect(hdc, clientRect, bgBrush);
    DeleteObject(bgBrush);

    SetBkMode(hdc, TRANSPARENT);

    // Fonts
    HFONT titleFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    HFONT uiFont = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    HFONT smallFont = CreateFont(14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");

    // Top Header Bar
    RECT headerRect = {220, 18, 620, 58};
    HBRUSH headerBrush = CreateSolidBrush(RGB(245, 120, 40));
    HBRUSH oldBrush = SelectObject(hdc, headerBrush);
    RoundRect(hdc, headerRect.left, headerRect.top, headerRect.right, headerRect.bottom, 16, 16);
    SelectObject(hdc, titleFont);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawText(hdc, "FREEDOX - FREE THE SPIDER", -1, &headerRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldBrush);
    DeleteObject(headerBrush);

    // Maze Outer Frame
    HBRUSH mazeBorder = CreateSolidBrush(RGB(120, 60, 20));
    RECT frameRect = {MAZE_X - 6, MAZE_Y - 6, MAZE_X + COLS * CELL_SIZE + 6, MAZE_Y + ROWS * CELL_SIZE + 6};
    FillRect(hdc, &frameRect, mazeBorder);
    DeleteObject(mazeBorder);

    // Draw Maze Cells
    HBRUSH floorBrush = CreateSolidBrush(RGB(255, 248, 220));
    HBRUSH wallBrush  = CreateSolidBrush(RGB(139, 69, 19));
    HBRUSH deadBrush  = CreateSolidBrush(RGB(255, 205, 205));
    HPEN gridPen      = CreatePen(PS_SOLID, 1, RGB(230, 220, 190));
    HPEN redXPen      = CreatePen(PS_SOLID, 4, RGB(220, 40, 40));

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int x = MAZE_X + c * CELL_SIZE;
            int y = MAZE_Y + r * CELL_SIZE;
            RECT cellRect = {x, y, x + CELL_SIZE, y + CELL_SIZE};

            if (maze[r][c] == WALL) {
                FillRect(hdc, &cellRect, wallBrush);
            } else if (state[r][c] == DEAD_END) {
                FillRect(hdc, &cellRect, deadBrush);
                HPEN oldP = SelectObject(hdc, redXPen);
                MoveToEx(hdc, x + 16, y + 16, NULL);
                LineTo(hdc, x + CELL_SIZE - 16, y + CELL_SIZE - 16);
                MoveToEx(hdc, x + CELL_SIZE - 16, y + 16, NULL);
                LineTo(hdc, x + 16, y + CELL_SIZE - 16);
                SelectObject(hdc, oldP);
            } else {
                FillRect(hdc, &cellRect, floorBrush);
            }

            // Subtle grid outline
            HPEN oldP = SelectObject(hdc, gridPen);
            HBRUSH oldB = SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, x, y, x + CELL_SIZE, y + CELL_SIZE);
            SelectObject(hdc, oldP);
            SelectObject(hdc, oldB);
        }
    }

    // Draw Current Path Line (connecting cells in stack)
    if (pathStack.top > 0) {
        HPEN pathPen = CreatePen(PS_DASH, 4, RGB(235, 130, 30));
        HPEN oldP = SelectObject(hdc, pathPen);
        for (int i = 0; i < pathStack.top; i++) {
            int x1 = MAZE_X + pathStack.data[i].col * CELL_SIZE + CELL_SIZE / 2;
            int y1 = MAZE_Y + pathStack.data[i].row * CELL_SIZE + CELL_SIZE / 2;
            int x2 = MAZE_X + pathStack.data[i + 1].col * CELL_SIZE + CELL_SIZE / 2;
            int y2 = MAZE_Y + pathStack.data[i + 1].row * CELL_SIZE + CELL_SIZE / 2;
            MoveToEx(hdc, x1, y1, NULL);
            LineTo(hdc, x2, y2);
        }
        SelectObject(hdc, oldP);
        DeleteObject(pathPen);
    }

    // Draw Start (A) and Exit (B) badges
    HBRUSH startBrush = CreateSolidBrush(RGB(220, 60, 60));
    HBRUSH exitBrush  = CreateSolidBrush(RGB(40, 175, 80));
    SelectObject(hdc, uiFont);
    SetTextColor(hdc, RGB(255, 255, 255));

    // A
    int ax = MAZE_X + startCell.col * CELL_SIZE + CELL_SIZE / 2;
    int ay = MAZE_Y + startCell.row * CELL_SIZE + CELL_SIZE / 2;
    SelectObject(hdc, startBrush);
    Ellipse(hdc, ax - 16, ay - 16, ax + 16, ay + 16);
    RECT aRect = {ax - 16, ay - 16, ax + 16, ay + 16};
    DrawText(hdc, "A", -1, &aRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // B
    int bx = MAZE_X + exitCell.col * CELL_SIZE + CELL_SIZE / 2;
    int by = MAZE_Y + exitCell.row * CELL_SIZE + CELL_SIZE / 2;
    SelectObject(hdc, exitBrush);
    Ellipse(hdc, bx - 16, by - 16, bx + 16, by + 16);
    RECT bRect = {bx - 16, by - 16, bx + 16, by + 16};
    DrawText(hdc, "B", -1, &bRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Draw Spider
    int sx = MAZE_X + spider.col * CELL_SIZE + CELL_SIZE / 2;
    int sy = MAZE_Y + spider.row * CELL_SIZE + CELL_SIZE / 2;
    drawSpider(hdc, sx, sy);

    // --- RIGHT SIDE: STACK PANEL ---
    int panelX = 525, panelY = 80, panelW = 285, panelH = 458;
    HBRUSH panelBg = CreateSolidBrush(RGB(255, 255, 255));
    SelectObject(hdc, panelBg);
    RoundRect(hdc, panelX, panelY, panelX + panelW, panelY + panelH, 16, 16);

    // Stack Header
    HBRUSH stackHdrBrush = CreateSolidBrush(RGB(245, 120, 40));
    SelectObject(hdc, stackHdrBrush);
    RECT shRect = {panelX + 15, panelY + 12, panelX + panelW - 15, panelY + 44};
    RoundRect(hdc, shRect.left, shRect.top, shRect.right, shRect.bottom, 10, 10);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawText(hdc, "LIVE STACK (DFS)", -1, &shRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Status Banner (Red for POP, Green for PUSH)
    HBRUSH statusBrush = CreateSolidBrush(isPopAction ? RGB(220, 50, 50) : RGB(40, 175, 80));
    SelectObject(hdc, statusBrush);
    RECT stRect = {panelX + 15, panelY + 54, panelX + panelW - 15, panelY + 86};
    RoundRect(hdc, stRect.left, stRect.top, stRect.right, stRect.bottom, 8, 8);
    SelectObject(hdc, smallFont);
    DrawText(hdc, statusText, -1, &stRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Draw Stack Elements (Top 10 items)
    int maxVisible = 10;
    int startIdx = (pathStack.top >= maxVisible) ? (pathStack.top - maxVisible + 1) : 0;
    int boxY = panelY + panelH - 55;

    for (int i = startIdx; i <= pathStack.top; i++) {
        bool isTop = (i == pathStack.top);
        HBRUSH boxBrush = CreateSolidBrush(isTop ? RGB(255, 200, 45) : RGB(240, 175, 105));
        SelectObject(hdc, boxBrush);

        RECT itemRect = {panelX + 35, boxY, panelX + panelW - 75, boxY + 28};
        RoundRect(hdc, itemRect.left, itemRect.top, itemRect.right, itemRect.bottom, 8, 8);

        char label[32];
        snprintf(label, sizeof(label), "(%d, %d)", pathStack.data[i].row, pathStack.data[i].col);
        SetTextColor(hdc, RGB(30, 30, 30));
        DrawText(hdc, label, -1, &itemRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        if (isTop) {
            RECT topRect = {panelX + panelW - 70, boxY, panelX + panelW - 10, boxY + 28};
            SetTextColor(hdc, RGB(220, 50, 50));
            DrawText(hdc, "<-- TOP", -1, &topRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        DeleteObject(boxBrush);
        boxY -= 34;
    }

    // Bottom Stats Bar
    char stats[128];
    snprintf(stats, sizeof(stats), "Total Moves: %d   |   Dead Ends Popped: %d   |   Press [R] to Replay", totalMoves, deadEnds);
    RECT footerRect = {40, 550, 810, 580};
    SelectObject(hdc, uiFont);
    SetTextColor(hdc, RGB(25, 65, 35));
    DrawText(hdc, stats, -1, &footerRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Cleanup
    DeleteObject(titleFont);
    DeleteObject(uiFont);
    DeleteObject(smallFont);
    DeleteObject(floorBrush);
    DeleteObject(wallBrush);
    DeleteObject(deadBrush);
    DeleteObject(gridPen);
    DeleteObject(redXPen);
    DeleteObject(startBrush);
    DeleteObject(exitBrush);
    DeleteObject(panelBg);
    DeleteObject(stackHdrBrush);
    DeleteObject(statusBrush);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            resetGame();
            SetTimer(hwnd, 1, 350, NULL); // 350ms per step
            return 0;

        case WM_TIMER:
            stepDFS();
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;

        case WM_KEYDOWN:
            if (wParam == 'R' || wParam == 'r') {
                resetGame();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT clientRect;
            GetClientRect(hwnd, &clientRect);

            // Double buffering to prevent flickering
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBM = CreateCompatibleBitmap(hdc, clientRect.right, clientRect.bottom);
            HBITMAP oldBM = SelectObject(memDC, memBM);

            drawScene(memDC, &clientRect);
            BitBlt(hdc, 0, 0, clientRect.right, clientRect.bottom, memDC, 0, 0, SRCCOPY);

            SelectObject(memDC, oldBM);
            DeleteObject(memBM);
            DeleteDC(memDC);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "FreedoxWindowClass";

    WNDCLASS wc = {0};
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0, CLASS_NAME, "Freedox - Free the Spider (DFS Stack)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 860, 635,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) return 0;

    ShowWindow(hwnd, nCmdShow);

    MSG msg = {0};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}