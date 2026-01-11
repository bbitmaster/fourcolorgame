/*
 * Four Color Grid Game for RG353PS (ROCKNIX)
 *
 * Goal: Color an n×n grid with 4 colors such that no axis-aligned rectangle
 * has all four corners the same color.
 *
 * Controls:
 *   D-pad / Left Stick: Move cursor
 *   A: Cycle color forward
 *   B: Cycle color backward
 *   X: Clear grid
 *   Y: Randomize grid
 *   L/R: Change grid size
 *   Start: Exit game
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include "SDL.h"

#define SCREEN_WIDTH  640
#define SCREEN_HEIGHT 480

/* Grid configuration */
#define MIN_GRID_SIZE 5
#define MAX_GRID_SIZE 17
#define MAX_CELLS (MAX_GRID_SIZE * MAX_GRID_SIZE)

/* Colors (ARGB format) */
#define COLOR_BG       0xFF1A1A2E
#define COLOR_RED      0xFFE74C3C
#define COLOR_BLUE     0xFF3498DB
#define COLOR_GREEN    0xFF2ECC71
#define COLOR_YELLOW   0xFFF1C40F
#define COLOR_WHITE    0xFFFFFFFF
#define COLOR_OVERLAY  0xAAFFFFFF
#define COLOR_ERROR    0xAAFF6666
#define COLOR_VALID    0xFF66FF66
#define COLOR_INVALID  0xFFFF6666
#define COLOR_CURSOR   0xFFFFFFFF
#define COLOR_GRIDLINE 0x33FFFFFF

static const Uint32 CELL_COLORS[4] = {
    COLOR_RED, COLOR_BLUE, COLOR_GREEN, COLOR_YELLOW
};

/* Grid size range (all sizes from 5 to 17) */
#define DEFAULT_GRID_SIZE 12

/* Game state */
typedef struct {
    int grid[MAX_GRID_SIZE][MAX_GRID_SIZE];
    int gridSize;
    int cursorX;
    int cursorY;
    int cellSize;
    int gridOffsetX;
    int gridOffsetY;
    int monoRectCount;
} GameState;

/* Rectangle structure for violations */
typedef struct {
    int r1, r2, c1, c2;
    int color;
} MonoRect;

#define MAX_RECTS 1000
static MonoRect monoRects[MAX_RECTS];
static int numMonoRects = 0;

/* Joystick dead zone */
#define JOYSTICK_DEADZONE 8000
#define REPEAT_DELAY_MS 200
#define REPEAT_RATE_MS 100

/* Input state for repeat handling */
static Uint32 lastMoveTime = 0;
static int lastMoveDir = -1; /* 0=up, 1=down, 2=left, 3=right */
static bool firstRepeat = true;

/* Function prototypes */
static void initGame(GameState *state);
static void resetGrid(GameState *state);
static void randomizeGrid(GameState *state);
static void calculateLayout(GameState *state);
static void findMonoRectangles(GameState *state);
static void render(SDL_Renderer *renderer, GameState *state);
static void drawCell(SDL_Renderer *renderer, int x, int y, int size, Uint32 color);
static void drawRect(SDL_Renderer *renderer, int x, int y, int w, int h, Uint32 color);
static void drawRectOutline(SDL_Renderer *renderer, int x, int y, int w, int h, Uint32 color, int thickness);
static void handleInput(GameState *state, SDL_Event *event, bool *running);
static void handleJoystickMovement(GameState *state, SDL_GameController *controller);
static void moveCursor(GameState *state, int dx, int dy);
static void cycleColor(GameState *state, int direction);
static void changeGridSize(GameState *state, int direction);
static void setColor(SDL_Renderer *renderer, Uint32 color);

/* Initialize game state */
static void initGame(GameState *state) {
    state->gridSize = DEFAULT_GRID_SIZE;
    state->cursorX = state->gridSize / 2;
    state->cursorY = state->gridSize / 2;
    state->monoRectCount = 0;
    randomizeGrid(state);  /* Start with random colors */
    calculateLayout(state);
}

/* Reset all cells to first color */
static void resetGrid(GameState *state) {
    for (int r = 0; r < state->gridSize; r++) {
        for (int c = 0; c < state->gridSize; c++) {
            state->grid[r][c] = 0;
        }
    }
}

/* Randomize all cells */
static void randomizeGrid(GameState *state) {
    for (int r = 0; r < state->gridSize; r++) {
        for (int c = 0; c < state->gridSize; c++) {
            state->grid[r][c] = rand() % 4;
        }
    }
}

/* Calculate cell size and grid position for current grid size */
static void calculateLayout(GameState *state) {
    /* Leave space for status bar at top (40px) */
    int availableWidth = SCREEN_WIDTH - 20;
    int availableHeight = SCREEN_HEIGHT - 60;

    /* Calculate cell size to fit grid */
    int cellW = availableWidth / state->gridSize;
    int cellH = availableHeight / state->gridSize;
    state->cellSize = (cellW < cellH) ? cellW : cellH;

    /* Clamp cell size */
    if (state->cellSize < 15) state->cellSize = 15;
    if (state->cellSize > 50) state->cellSize = 50;

    /* Center grid */
    int gridWidth = state->cellSize * state->gridSize;
    int gridHeight = state->cellSize * state->gridSize;
    state->gridOffsetX = (SCREEN_WIDTH - gridWidth) / 2;
    state->gridOffsetY = 50 + (SCREEN_HEIGHT - 50 - gridHeight) / 2;
}

/* Find all monochromatic rectangles (optimized) */
static void findMonoRectangles(GameState *state) {
    numMonoRects = 0;

    /* For each color, find rectangles */
    for (int color = 0; color < 4; color++) {
        /* For each pair of rows */
        for (int r1 = 0; r1 < state->gridSize && numMonoRects < MAX_RECTS; r1++) {
            for (int r2 = r1 + 1; r2 < state->gridSize && numMonoRects < MAX_RECTS; r2++) {
                /* Find columns where both rows have this color */
                int commonCols[MAX_GRID_SIZE];
                int numCommon = 0;

                for (int c = 0; c < state->gridSize; c++) {
                    if (state->grid[r1][c] == color && state->grid[r2][c] == color) {
                        commonCols[numCommon++] = c;
                    }
                }

                /* Each pair of common columns forms a mono rectangle */
                for (int i = 0; i < numCommon && numMonoRects < MAX_RECTS; i++) {
                    for (int j = i + 1; j < numCommon && numMonoRects < MAX_RECTS; j++) {
                        monoRects[numMonoRects].r1 = r1;
                        monoRects[numMonoRects].r2 = r2;
                        monoRects[numMonoRects].c1 = commonCols[i];
                        monoRects[numMonoRects].c2 = commonCols[j];
                        monoRects[numMonoRects].color = color;
                        numMonoRects++;
                    }
                }
            }
        }
    }

    state->monoRectCount = numMonoRects;
}

/* Set renderer color from ARGB */
static void setColor(SDL_Renderer *renderer, Uint32 color) {
    Uint8 a = (color >> 24) & 0xFF;
    Uint8 r = (color >> 16) & 0xFF;
    Uint8 g = (color >> 8) & 0xFF;
    Uint8 b = color & 0xFF;
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

/* Draw filled rectangle */
static void drawRect(SDL_Renderer *renderer, int x, int y, int w, int h, Uint32 color) {
    setColor(renderer, color);
    SDL_Rect rect = {x, y, w, h};
    SDL_RenderFillRect(renderer, &rect);
}

/* Draw rectangle outline */
static void drawRectOutline(SDL_Renderer *renderer, int x, int y, int w, int h, Uint32 color, int thickness) {
    setColor(renderer, color);
    for (int i = 0; i < thickness; i++) {
        SDL_Rect rect = {x + i, y + i, w - 2*i, h - 2*i};
        SDL_RenderDrawRect(renderer, &rect);
    }
}

/* Draw a single cell */
static void drawCell(SDL_Renderer *renderer, int x, int y, int size, Uint32 color) {
    int padding = 1;
    drawRect(renderer, x + padding, y + padding, size - 2*padding, size - 2*padding, color);
}

/* Draw line between two points */
static void drawLine(SDL_Renderer *renderer, int x1, int y1, int x2, int y2, Uint32 color) {
    setColor(renderer, color);
    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
}

/* Simple 3x5 pixel font for digits 0-9 */
static const unsigned char DIGIT_FONT[10][5] = {
    {0x7, 0x5, 0x5, 0x5, 0x7}, /* 0 */
    {0x2, 0x6, 0x2, 0x2, 0x7}, /* 1 */
    {0x7, 0x1, 0x7, 0x4, 0x7}, /* 2 */
    {0x7, 0x1, 0x7, 0x1, 0x7}, /* 3 */
    {0x5, 0x5, 0x7, 0x1, 0x1}, /* 4 */
    {0x7, 0x4, 0x7, 0x1, 0x7}, /* 5 */
    {0x7, 0x4, 0x7, 0x5, 0x7}, /* 6 */
    {0x7, 0x1, 0x1, 0x1, 0x1}, /* 7 */
    {0x7, 0x5, 0x7, 0x5, 0x7}, /* 8 */
    {0x7, 0x5, 0x7, 0x1, 0x7}, /* 9 */
};

/* Draw a single digit at position (x, y) with given scale */
static void drawDigit(SDL_Renderer *renderer, int digit, int x, int y, int scale, Uint32 color) {
    if (digit < 0 || digit > 9) return;
    setColor(renderer, color);
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            if (DIGIT_FONT[digit][row] & (1 << (2 - col))) {
                SDL_Rect pixel = {x + col * scale, y + row * scale, scale, scale};
                SDL_RenderFillRect(renderer, &pixel);
            }
        }
    }
}

/* Draw a number (up to 2 digits) at position */
static void drawNumber(SDL_Renderer *renderer, int num, int x, int y, int scale, Uint32 color) {
    if (num >= 10) {
        drawDigit(renderer, num / 10, x, y, scale, color);
        drawDigit(renderer, num % 10, x + 4 * scale, y, scale, color);
    } else {
        drawDigit(renderer, num, x, y, scale, color);
    }
}

/* Render the game */
static void render(SDL_Renderer *renderer, GameState *state) {
    /* Clear background */
    setColor(renderer, COLOR_BG);
    SDL_RenderClear(renderer);

    /* Draw status bar - indicator square and conflict count */
    if (state->monoRectCount == 0) {
        /* Draw green indicator for valid */
        drawRect(renderer, 10, 10, 20, 20, COLOR_VALID);
    } else {
        /* Draw red indicator for conflicts */
        drawRect(renderer, 10, 10, 20, 20, COLOR_INVALID);
        /* Draw conflict count next to indicator */
        int count = state->monoRectCount;
        int x = 38;
        int scale = 3;
        if (count >= 100) {
            drawDigit(renderer, (count / 100) % 10, x, 12, scale, COLOR_INVALID);
            x += 4 * scale;
        }
        if (count >= 10) {
            drawDigit(renderer, (count / 10) % 10, x, 12, scale, COLOR_INVALID);
            x += 4 * scale;
        }
        drawDigit(renderer, count % 10, x, 12, scale, COLOR_INVALID);
    }

    /* Draw cells */
    for (int r = 0; r < state->gridSize; r++) {
        for (int c = 0; c < state->gridSize; c++) {
            int x = state->gridOffsetX + c * state->cellSize;
            int y = state->gridOffsetY + r * state->cellSize;
            Uint32 color = CELL_COLORS[state->grid[r][c]];
            drawCell(renderer, x, y, state->cellSize, color);
        }
    }

    /* Draw grid lines */
    setColor(renderer, COLOR_GRIDLINE);
    for (int i = 0; i <= state->gridSize; i++) {
        int x = state->gridOffsetX + i * state->cellSize;
        int y = state->gridOffsetY + i * state->cellSize;
        SDL_RenderDrawLine(renderer, x, state->gridOffsetY, x,
                          state->gridOffsetY + state->gridSize * state->cellSize);
        SDL_RenderDrawLine(renderer, state->gridOffsetX, y,
                          state->gridOffsetX + state->gridSize * state->cellSize, y);
    }

    /* Draw monochromatic rectangle overlays (limit for performance) */
    int maxDraw = 30;
    for (int i = 0; i < numMonoRects && i < maxDraw; i++) {
        MonoRect *mr = &monoRects[i];

        /* Calculate center points of corner cells */
        int x1 = state->gridOffsetX + mr->c1 * state->cellSize + state->cellSize / 2;
        int y1 = state->gridOffsetY + mr->r1 * state->cellSize + state->cellSize / 2;
        int x2 = state->gridOffsetX + mr->c2 * state->cellSize + state->cellSize / 2;
        int y2 = state->gridOffsetY + mr->r2 * state->cellSize + state->cellSize / 2;

        /* Draw rectangle outline connecting corners */
        drawLine(renderer, x1, y1, x2, y1, COLOR_OVERLAY);
        drawLine(renderer, x2, y1, x2, y2, COLOR_OVERLAY);
        drawLine(renderer, x2, y2, x1, y2, COLOR_OVERLAY);
        drawLine(renderer, x1, y2, x1, y1, COLOR_OVERLAY);

        /* Draw diagonals */
        drawLine(renderer, x1, y1, x2, y2, COLOR_ERROR);
        drawLine(renderer, x2, y1, x1, y2, COLOR_ERROR);

        /* Draw corner markers */
        int markerSize = state->cellSize / 5;
        if (markerSize < 3) markerSize = 3;

        setColor(renderer, 0x88FFFFFF);
        SDL_Rect corner1 = {x1 - markerSize/2, y1 - markerSize/2, markerSize, markerSize};
        SDL_Rect corner2 = {x2 - markerSize/2, y1 - markerSize/2, markerSize, markerSize};
        SDL_Rect corner3 = {x1 - markerSize/2, y2 - markerSize/2, markerSize, markerSize};
        SDL_Rect corner4 = {x2 - markerSize/2, y2 - markerSize/2, markerSize, markerSize};
        SDL_RenderFillRect(renderer, &corner1);
        SDL_RenderFillRect(renderer, &corner2);
        SDL_RenderFillRect(renderer, &corner3);
        SDL_RenderFillRect(renderer, &corner4);
    }

    /* Draw cursor */
    int cursorX = state->gridOffsetX + state->cursorX * state->cellSize;
    int cursorY = state->gridOffsetY + state->cursorY * state->cellSize;
    drawRectOutline(renderer, cursorX + 2, cursorY + 2,
                    state->cellSize - 4, state->cellSize - 4, COLOR_CURSOR, 3);

    /* Draw grid size in top-right corner: "NxN" format */
    int scale = 3;
    int digitWidth = 4 * scale;  /* 3 pixels + 1 spacing */
    int digitHeight = 5 * scale;
    int xWidth = 3 * scale;  /* 'x' is smaller */

    /* Calculate position (top-right with padding) */
    int sizeX = SCREEN_WIDTH - 10 - (state->gridSize >= 10 ? digitWidth * 2 : digitWidth) - xWidth - (state->gridSize >= 10 ? digitWidth * 2 : digitWidth);
    int sizeY = 10;

    /* Draw first number */
    drawNumber(renderer, state->gridSize, sizeX, sizeY, scale, 0xAAFFFFFF);
    sizeX += (state->gridSize >= 10 ? digitWidth * 2 : digitWidth);

    /* Draw 'x' as a simple cross */
    setColor(renderer, 0xAAFFFFFF);
    int xMidX = sizeX + xWidth / 2;
    int xMidY = sizeY + digitHeight / 2;
    SDL_RenderDrawLine(renderer, xMidX - 3, xMidY - 4, xMidX + 3, xMidY + 4);
    SDL_RenderDrawLine(renderer, xMidX + 3, xMidY - 4, xMidX - 3, xMidY + 4);
    sizeX += xWidth;

    /* Draw second number */
    drawNumber(renderer, state->gridSize, sizeX, sizeY, scale, 0xAAFFFFFF);

    SDL_RenderPresent(renderer);
}

/* Move cursor with wrapping */
static void moveCursor(GameState *state, int dx, int dy) {
    state->cursorX += dx;
    state->cursorY += dy;

    /* Wrap around */
    if (state->cursorX < 0) state->cursorX = state->gridSize - 1;
    if (state->cursorX >= state->gridSize) state->cursorX = 0;
    if (state->cursorY < 0) state->cursorY = state->gridSize - 1;
    if (state->cursorY >= state->gridSize) state->cursorY = 0;
}

/* Cycle the color at cursor position */
static void cycleColor(GameState *state, int direction) {
    int *cell = &state->grid[state->cursorY][state->cursorX];
    *cell = (*cell + direction + 4) % 4;
    findMonoRectangles(state);
}

/* Change grid size */
static void changeGridSize(GameState *state, int direction) {
    state->gridSize += direction;

    /* Wrap around between MIN and MAX */
    if (state->gridSize < MIN_GRID_SIZE) state->gridSize = MAX_GRID_SIZE;
    if (state->gridSize > MAX_GRID_SIZE) state->gridSize = MIN_GRID_SIZE;

    /* Clamp cursor */
    if (state->cursorX >= state->gridSize) state->cursorX = state->gridSize - 1;
    if (state->cursorY >= state->gridSize) state->cursorY = state->gridSize - 1;

    randomizeGrid(state);  /* Randomize when changing size */
    calculateLayout(state);
    findMonoRectangles(state);
}

/* Handle joystick/analog stick for cursor movement with repeat */
static void handleJoystickMovement(GameState *state, SDL_GameController *controller) {
    if (controller == NULL) return;

    Uint32 now = SDL_GetTicks();
    int dx = 0, dy = 0;
    int currentDir = -1;

    /* Check D-pad */
    if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP)) {
        dy = -1; currentDir = 0;
    } else if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) {
        dy = 1; currentDir = 1;
    } else if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) {
        dx = -1; currentDir = 2;
    } else if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) {
        dx = 1; currentDir = 3;
    }

    /* Check left analog stick if no D-pad input */
    if (currentDir == -1) {
        Sint16 axisX = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
        Sint16 axisY = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);

        if (axisX < -JOYSTICK_DEADZONE) { dx = -1; currentDir = 2; }
        else if (axisX > JOYSTICK_DEADZONE) { dx = 1; currentDir = 3; }

        if (axisY < -JOYSTICK_DEADZONE) { dy = -1; currentDir = 0; }
        else if (axisY > JOYSTICK_DEADZONE) { dy = 1; currentDir = 1; }
    }

    /* Handle input with repeat */
    if (currentDir != -1) {
        Uint32 delay = firstRepeat ? REPEAT_DELAY_MS : REPEAT_RATE_MS;

        if (currentDir != lastMoveDir) {
            /* New direction - move immediately */
            moveCursor(state, dx, dy);
            lastMoveDir = currentDir;
            lastMoveTime = now;
            firstRepeat = true;
        } else if (now - lastMoveTime >= delay) {
            /* Same direction held - repeat */
            moveCursor(state, dx, dy);
            lastMoveTime = now;
            firstRepeat = false;
        }
    } else {
        /* No input - reset repeat state */
        lastMoveDir = -1;
        firstRepeat = true;
    }
}

/* Handle input events */
static void handleInput(GameState *state, SDL_Event *event, bool *running) {
    switch (event->type) {
        case SDL_QUIT:
            *running = false;
            break;

        case SDL_KEYDOWN:
            switch (event->key.keysym.sym) {
                case SDLK_ESCAPE:
                case SDLK_q:
                    *running = false;
                    break;
                case SDLK_UP:
                    moveCursor(state, 0, -1);
                    break;
                case SDLK_DOWN:
                    moveCursor(state, 0, 1);
                    break;
                case SDLK_LEFT:
                    moveCursor(state, -1, 0);
                    break;
                case SDLK_RIGHT:
                    moveCursor(state, 1, 0);
                    break;
                case SDLK_SPACE:
                case SDLK_RETURN:
                    cycleColor(state, 1);
                    break;
                case SDLK_BACKSPACE:
                    cycleColor(state, -1);
                    break;
                case SDLK_c:
                    resetGrid(state);
                    findMonoRectangles(state);
                    break;
                case SDLK_r:
                    randomizeGrid(state);
                    findMonoRectangles(state);
                    break;
                case SDLK_LEFTBRACKET:
                    changeGridSize(state, -1);
                    break;
                case SDLK_RIGHTBRACKET:
                    changeGridSize(state, 1);
                    break;
                case SDLK_1:
                    state->grid[state->cursorY][state->cursorX] = 0;
                    findMonoRectangles(state);
                    break;
                case SDLK_2:
                    state->grid[state->cursorY][state->cursorX] = 1;
                    findMonoRectangles(state);
                    break;
                case SDLK_3:
                    state->grid[state->cursorY][state->cursorX] = 2;
                    findMonoRectangles(state);
                    break;
                case SDLK_4:
                    state->grid[state->cursorY][state->cursorX] = 3;
                    findMonoRectangles(state);
                    break;
            }
            break;

        case SDL_CONTROLLERBUTTONDOWN:
            switch (event->cbutton.button) {
                case SDL_CONTROLLER_BUTTON_START:
                    *running = false;
                    break;
                case SDL_CONTROLLER_BUTTON_A:
                    cycleColor(state, 1);
                    break;
                case SDL_CONTROLLER_BUTTON_B:
                    cycleColor(state, -1);
                    break;
                case SDL_CONTROLLER_BUTTON_X:
                    resetGrid(state);
                    findMonoRectangles(state);
                    break;
                case SDL_CONTROLLER_BUTTON_Y:
                    randomizeGrid(state);
                    findMonoRectangles(state);
                    break;
                case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                    changeGridSize(state, -1);
                    break;
                case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                    changeGridSize(state, 1);
                    break;
            }
            break;
    }
}

int main(int argc, char *argv[]) {
    srand((unsigned)time(NULL));

    /* Initialize SDL */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) < 0) {
        fprintf(stderr, "Unable to init SDL: %s\n", SDL_GetError());
        return 1;
    }
    atexit(SDL_Quit);

    /* Create window */
    SDL_Window *window = SDL_CreateWindow(
        "Four Color Grid",
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_FULLSCREEN
    );

    if (window == NULL) {
        fprintf(stderr, "Unable to create window: %s\n", SDL_GetError());
        return 1;
    }

    /* Create renderer */
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (renderer == NULL) {
        fprintf(stderr, "Unable to create renderer: %s\n", SDL_GetError());
        return 1;
    }

    /* Enable alpha blending */
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    /* Open game controller */
    SDL_GameController *controller = NULL;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            if (controller) {
                fprintf(stderr, "Opened controller: %s\n", SDL_GameControllerName(controller));
                break;
            }
        }
    }

    /* Initialize game state */
    GameState state;
    initGame(&state);
    findMonoRectangles(&state);

    /* Main loop */
    bool running = true;
    Uint32 lastFrame = SDL_GetTicks();

    while (running) {
        /* Process events */
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            handleInput(&state, &event, &running);
        }

        /* Handle continuous joystick input */
        handleJoystickMovement(&state, controller);

        /* Render */
        render(renderer, &state);

        /* Cap frame rate to ~60 FPS */
        Uint32 frameTime = SDL_GetTicks() - lastFrame;
        if (frameTime < 16) {
            SDL_Delay(16 - frameTime);
        }
        lastFrame = SDL_GetTicks();
    }

    /* Cleanup */
    if (controller) {
        SDL_GameControllerClose(controller);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    return 0;
}
