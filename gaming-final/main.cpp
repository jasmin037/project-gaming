#include <allegro.h>
#include <math.h>
#include <time.h>

#define WIDTH 800
#define HEIGHT 600
#define NUM_STARS 100
#define WINNING_SCORE 5
#define WHITE            makecol(255, 255, 255)
#define COLOR_SHIP       makecol(0, 200, 255)
#define COLOR_THRUSTER   makecol(255, 100, 0)
#define COLOR_LASER      makecol(255, 50, 50)
#define COLOR_EXPLOSION  makecol(255, 255, 0)
#define COLOR_STAR       makecol(255, 255, 255)
#define COLOR_WINNER     makecol(0, 255, 100)

struct PLAYER {
    float x, y;
    int score;
    int size;
    int is_dead;
    int death_timer;
};

struct STAR {
    int x, y, speed;
};

PLAYER p1, p2;
STAR stars[NUM_STARS];
struct { float x, y; int active; } laser;
int p2_exploding = 0;
int p2_timer = 0;
int winner = 0;
BITMAP *buffer;

int check_collision(float x1, float y1, float x2, float y2, int r1, int r2) {
    return (sqrt(pow(x1 - x2, 2) + pow(y1 - y2, 2)) < (r1 + r2));
}

void update_stars() {
    for (int i = 0; i < NUM_STARS; i++) {
        stars[i].x -= stars[i].speed;
        if (stars[i].x < 0) {
            stars[i].x = WIDTH;
            stars[i].y = rand() % HEIGHT;
        }
        putpixel(buffer, stars[i].x, stars[i].y, COLOR_STAR);
    }
}

void draw_spaceship(BITMAP *bmp, float x, float y, int size) {
    int thr = rand() % 5;
    triangle(bmp, x - size - thr, y, x - size, y - size/2, x - size, y + size/2, COLOR_THRUSTER);
    triangle(bmp, x + size + 5, y, x - size, y - size, x - size, y + size, COLOR_SHIP);
    triangle(bmp, x + size/2, y, x - size/2, y - size/3, x - size/2, y + size/3, makecol(200, 255, 255));
}

void reset_game() {
    p1.x = 100; p1.y = 300; p1.size = 20; p1.score = 0; p1.is_dead = 0; // الحجم رجع 20
    p2.x = 700; p2.y = 300; p2.size = 35; p2.score = 0; // الحجم رجع 35 (كبير ومميز)
    winner = 0;
    laser.active = 0;
}

int main() {
    allegro_init();
    install_keyboard(); install_mouse(); install_timer();
    srand(time(NULL));
    set_color_depth(16);
    set_gfx_mode(GFX_AUTODETECT_WINDOWED, WIDTH, HEIGHT, 0, 0);
    buffer = create_bitmap(WIDTH, HEIGHT);

    for (int i = 0; i < NUM_STARS; i++) {
        stars[i].x = rand() % WIDTH; stars[i].y = rand() % HEIGHT;
        stars[i].speed = 1 + rand() % 3;
    }

    reset_game();

    while (!key[KEY_ESC]) {
        clear_bitmap(buffer);
        update_stars();

        if (winner == 0) {
            if (!p1.is_dead) {
                if (key[KEY_W] && p1.y > 25) p1.y -= 6;
                if (key[KEY_S] && p1.y < HEIGHT-25) p1.y += 6;
                if (key[KEY_A] && p1.x > 25) p1.x -= 6;
                if (key[KEY_D] && p1.x < WIDTH-25) p1.x += 6;
                if (key[KEY_SPACE] && !laser.active) {
                    laser.active = 1; laser.x = p1.x + 20; laser.y = p1.y;
                }
            }

            if (!p2_exploding) {
                p2.x = mouse_x; p2.y = mouse_y;
            }

            if (laser.active) {
                laser.x += 12;
                if (laser.x > WIDTH) laser.active = 0;
                if (!p2_exploding && check_collision(laser.x, laser.y, p2.x, p2.y, 5, p2.size)) {
                    p1.score++; laser.active = 0; p2_exploding = 1; p2_timer = 20;
                    if (p1.score >= WINNING_SCORE) winner = 1;
                }
            }

            if (!p1.is_dead && !p2_exploding && check_collision(p1.x, p1.y, p2.x, p2.y, p1.size, p2.size)) {
                p1.is_dead = 1; p1.death_timer = 30; p1.score = 0;
                p2.score++;
                if (p2.score >= WINNING_SCORE) winner = 2;
            }

            if (p1.is_dead) {
                for(int i=0; i<8; i++) circlefill(buffer, p1.x + rand()%40-20, p1.y + rand()%40-20, rand()%12, COLOR_SHIP);
                p1.death_timer--;
                if (p1.death_timer <= 0) { p1.is_dead = 0; p1.x = 100; p1.y = 300; }
            } else draw_spaceship(buffer, p1.x, p1.y, p1.size);

            if (p2_exploding) {
                for(int i=0; i<5; i++) circlefill(buffer, p2.x + rand()%60-30, p2.y + rand()%60-30, rand()%20, COLOR_EXPLOSION);
                p2_timer--;
                if (p2_timer <= 0) p2_exploding = 0;
            } else {
                for(int r = p2.size; r > 0; r--) circlefill(buffer, p2.x, p2.y, r, makecol(100+r*2, 100+r*2, 110+r*2));
            }
            if (laser.active) rectfill(buffer, laser.x, laser.y-2, laser.x+20, laser.y+2, COLOR_LASER);

        } else {
            textprintf_centre_ex(buffer, font, WIDTH/2, HEIGHT/2 - 20, COLOR_WINNER, -1, "PLAYER %d WINS!", winner);
            textprintf_centre_ex(buffer, font, WIDTH/2, HEIGHT/2 + 10, WHITE, -1, "Press 'R' to Restart or 'ESC' to Quit");
            if (key[KEY_R]) reset_game();
        }

        textprintf_ex(buffer, font, 20, 20, COLOR_SHIP, -1, "Ship (KBD): %d", p1.score);
        textprintf_ex(buffer, font, 20, 40, makecol(180,180,180), -1, "Comet (Mouse): %d", p2.score);

        blit(buffer, screen, 0, 0, 0, 0, WIDTH, HEIGHT);
        rest(15);
    }
    destroy_bitmap(buffer);
    return 0;
}
END_OF_MAIN()
