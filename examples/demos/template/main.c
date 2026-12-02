#include "../../../include/feb.h"

#define PAC_SIZE 8
#define MAX_X (FEB_SCREEN_WIDTH - PAC_SIZE)
#define MAX_Y (FEB_SCREEN_HEIGHT - PAC_SIZE)

static const uint8_t pac_open[8] = {
    0x3C, 0x7E, 0xFC, 0xF8,
    0xF8, 0xFC, 0x7E, 0x3C
};

static const uint8_t pac_closed[8] = {
    0x3C, 0x7E, 0xFF, 0xFF,
    0xFF, 0xFF, 0x7E, 0x3C
};

int main(void) {
    uint8_t x = 60;
    uint8_t y = 28;
    uint8_t mouth = 0;

    feb_set_high_res(true);
    feb_clear_screen();

    feb_draw_sprite(x, y, pac_closed, PAC_SIZE);

    while (1) {
        uint8_t key = feb_wait_key();

        /* Erase the previous sprite */
        if (mouth)
            feb_draw_sprite(x, y, pac_open, PAC_SIZE);
        else
            feb_draw_sprite(x, y, pac_closed, PAC_SIZE);

        switch (key) {
            case FEB_KEY_UP:
                if (y >= 2) y -= 2;
                break;

            case FEB_KEY_DOWN:
                if (y + 2 <= MAX_Y) y += 2;
                break;

            case FEB_KEY_LEFT:
                if (x >= 2) x -= 2;
                break;

            case FEB_KEY_RIGHT:
                if (x + 2 <= MAX_X) x += 2;
                break;
        }

        mouth ^= 1;

        /* Draw Pac-Man */
        if (mouth)
            feb_draw_sprite(x, y, pac_open, PAC_SIZE);
        else
            feb_draw_sprite(x, y, pac_closed, PAC_SIZE);
    }

    return 0;
}
