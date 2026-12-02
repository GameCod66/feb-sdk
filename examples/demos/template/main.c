#include "feb.h"
#include <stdint.h>
#include <stdbool.h>

#define COLS 15
#define ROWS 6
#define TILE 8
#define START_X 4
#define START_Y 13

const char *level[ROWS] = {
    "###############",
    "#.............#",
    "#.###.###.###.#",
    "#o....#....o..#",
    "#.###.#.###.#.#",
    "#.............#"
};

char maze[ROWS][COLS + 1];

uint8_t pacX, pacY;
uint8_t direction = 0;
uint8_t lives = 3;
uint16_t score = 0;
uint8_t dotsLeft = 0;
uint16_t powerTimer = 0;
uint16_t frame = 0;
uint8_t gameState = 0;

typedef struct {
    uint8_t x;
    uint8_t y;
    uint8_t startX;
    uint8_t startY;
} Ghost;

Ghost ghosts[3] = {
    {7, 3, 7, 3},
    {13, 1, 13, 1},
    {7, 5, 7, 5}
};

const int8_t dx[5] = {0, 0, 0, -1, 1};
const int8_t dy[5] = {0, -1, 1, 0, 0};

bool canMove(uint8_t x, uint8_t y, uint8_t dir) {
    int nx = x + dx[dir];
    int ny = y + dy[dir];

    if (nx < 0 || nx >= COLS || ny < 0 || ny >= ROWS)
        return false;

    return maze[ny][nx] != '#';
}

void resetPositions(void) {
    pacX = 1;
    pacY = 1;
    direction = 0;

    for (int i = 0; i < 3; i++) {
        ghosts[i].x = ghosts[i].startX;
        ghosts[i].y = ghosts[i].startY;
    }
}

void initGame(void) {
    dotsLeft = 0;
    score = 0;
    lives = 3;
    powerTimer = 0;
    frame = 0;

    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            maze[y][x] = level[y][x];

            if (maze[y][x] == '.' || maze[y][x] == 'o')
                dotsLeft++;
        }
        maze[y][COLS] = '\0';
    }

    resetPositions();
}

void collectDot(void) {
    char tile = maze[pacY][pacX];

    if (tile == '.') {
        score += 10;
        dotsLeft--;
        maze[pacY][pacX] = ' ';
    }

    if (tile == 'o') {
        score += 50;
        dotsLeft--;
        maze[pacY][pacX] = ' ';
        powerTimer = 180;
    }

    if (dotsLeft == 0)
        gameState = 2;
}

void movePacman(uint8_t keys) {
    if (keys & FEB_BTN_UP)
        direction = 1;
    else if (keys & FEB_BTN_DOWN)
        direction = 2;
    else if (keys & FEB_BTN_LEFT)
        direction = 3;
    else if (keys & FEB_BTN_RIGHT)
        direction = 4;

    if (direction != 0 && canMove(pacX, pacY, direction)) {
        pacX += dx[direction];
        pacY += dy[direction];
        collectDot();
    }
}

void moveGhosts(void) {
    for (int i = 0; i < 3; i++) {
        uint8_t choices[4];
        uint8_t count = 0;

        for (uint8_t d = 1; d <= 4; d++) {
            if (canMove(ghosts[i].x, ghosts[i].y, d))
                choices[count++] = d;
        }

        if (count > 0) {
            uint8_t choice = feb_rand(3) % count;
            uint8_t d = choices[choice];

            ghosts[i].x += dx[d];
            ghosts[i].y += dy[d];
        }
    }
}

void checkCollisions(void) {
    for (int i = 0; i < 3; i++) {
        if (pacX == ghosts[i].x && pacY == ghosts[i].y) {
            if (powerTimer > 0) {
                score += 200;
                ghosts[i].x = ghosts[i].startX;
                ghosts[i].y = ghosts[i].startY;
            } else {
                lives--;

                if (lives == 0) {
                    gameState = 3;
                } else {
                    resetPositions();
                }
                return;
            }
        }
    }
}

void drawMaze(void) {
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            uint8_t px = START_X + x * TILE;
            uint8_t py = START_Y + y * TILE;

            if (maze[y][x] == '#') {
                feb_fill_rect(px + 1, py + 1, 6, 6);
            } else if (maze[y][x] == '.') {
                feb_fill_circle(px + 4, py + 4, 1);
            } else if (maze[y][x] == 'o') {
                if ((frame / 10) % 2 == 0)
                    feb_fill_circle(px + 4, py + 4, 2);
            }
        }
    }
}

void drawPacman(void) {
    uint8_t cx = START_X + pacX * TILE + 4;
    uint8_t cy = START_Y + pacY * TILE + 4;

    feb_fill_circle(cx, cy, 3);

    if (direction != 0) {
        feb_set_draw_mode(FEB_DRAW_MODE_CLEAR);
        feb_draw_line(
            cx, cy,
            cx + dx[direction] * 3,
            cy + dy[direction] * 3
        );
        feb_set_draw_mode(FEB_DRAW_MODE_SET);
    }
}

void drawGhosts(void) {
    for (int i = 0; i < 3; i++) {
        uint8_t cx = START_X + ghosts[i].x * TILE + 4;
        uint8_t cy = START_Y + ghosts[i].y * TILE + 4;

        if (powerTimer > 0 && (frame / 5) % 2 == 0)
            continue;

        feb_fill_circle(cx, cy, 3);
        feb_fill_rect(cx - 3, cy, 6, 3);

        feb_set_draw_mode(FEB_DRAW_MODE_CLEAR);
        feb_fill_circle(cx - 1, cy - 1, 1);
        feb_fill_circle(cx + 2, cy - 1, 1);
        feb_set_draw_mode(FEB_DRAW_MODE_SET);
    }
}

void drawHUD(void) {
    feb_draw_string(2, 1, "SCORE", FEB_FONT_4X6);
    feb_draw_number(27, 1, score, FEB_FONT_4X6);

    feb_draw_string(78, 1, "LIVES", FEB_FONT_4X6);
    feb_draw_number(108, 1, lives, FEB_FONT_4X6);

    if (powerTimer > 0)
        feb_draw_string(2, 7, "POWER!", FEB_FONT_4X6);
}

void drawGame(void) {
    feb_clear_screen();
    feb_set_draw_mode(FEB_DRAW_MODE_SET);

    drawHUD();
    drawMaze();
    drawGhosts();
    drawPacman();
}

void drawTitle(void) {
    feb_clear_screen();
    feb_draw_string(29, 8, "PAC-MAN", FEB_FONT_RETRO_8X8);
    feb_draw_string(13, 28, "COLLECT ALL DOTS", FEB_FONT_4X6);
    feb_draw_string(10, 40, "AVOID THE GHOSTS", FEB_FONT_4X6);
    feb_draw_string(14, 54, "PRESS ANY BUTTON", FEB_FONT_4X6);
}

void drawEndScreen(bool won) {
    feb_clear_screen();

    if (won)
        feb_draw_string(35, 12, "YOU WIN!", FEB_FONT_RETRO_8X8);
    else
        feb_draw_string(22, 12, "GAME OVER", FEB_FONT_RETRO_8X8);

    feb_draw_string(20, 32, "FINAL SCORE:", FEB_FONT_4X6);
    feb_draw_number(65, 32, score, FEB_FONT_4X6);
    feb_draw_string(14, 52, "PRESS TO RESTART", FEB_FONT_4X6);
}

int main(void) {
    feb_set_high_res(true);
    feb_set_draw_mode(FEB_DRAW_MODE_SET);

    initGame();

    while (1) {
        uint8_t keys = feb_get_keys();

        if (gameState == 0) {
            drawTitle();

            if (keys != 0) {
                gameState = 1;
                feb_delay_frames(10);
            }

            feb_delay_frames(2);
            continue;
        }

        if (gameState == 2 || gameState == 3) {
            drawEndScreen(gameState == 2);

            if (keys != 0) {
                initGame();
                gameState = 1;
                feb_delay_frames(10);
            }

            feb_delay_frames(2);
            continue;
        }

        frame++;

        if (powerTimer > 0)
            powerTimer--;

        if (frame % 5 == 0)
            movePacman(keys);

        if (frame % 10 == 0)
            moveGhosts();

        checkCollisions();

        if (gameState == 1)
            drawGame();

        feb_delay_frames(2);
    }

    return 0;
}
