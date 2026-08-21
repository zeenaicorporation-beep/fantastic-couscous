/* ============================================================================
 * Kerkil OS - Pong Game (pong.c)
 * ============================================================================
 * Clássico jogo Pong para dois jogadores
 * ============================================================================
 */

typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;

#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 768

#define COLOR_BLACK     0xFF000000
#define COLOR_WHITE     0xFFFFFFFF
#define COLOR_GRAY      0xFF808080

#define PADDLE_W 15
#define PADDLE_H 100
#define BALL_SIZE 15

extern void vesa_fillrect(u32 x, u32 y, u32 w, u32 h, u32 color);
extern void vesa_puts(u32 x, u32 y, const char* str, u32 color);

static s32 paddle1_y = SCREEN_HEIGHT/2 - PADDLE_H/2;
static s32 paddle2_y = SCREEN_HEIGHT/2 - PADDLE_H/2;
static s32 ball_x = SCREEN_WIDTH/2;
static s32 ball_y = SCREEN_HEIGHT/2;
static s32 ball_dx = 5;
static s32 ball_dy = 3;
static u32 score1 = 0, score2 = 0;

static void draw_rect(u32 x, u32 y, u32 w, u32 h, u32 color) {
    vesa_fillrect(x, y, w, h, color);
}

static void reset_ball(void) {
    ball_x = SCREEN_WIDTH/2;
    ball_y = SCREEN_HEIGHT/2;
    ball_dx = -ball_dx;
    ball_dy = 3;
}

static void update(void) {
    ball_x += ball_dx;
    ball_y += ball_dy;
    
    /* Colisão com topo/base */
    if (ball_y <= 0 || ball_y >= SCREEN_HEIGHT - BALL_SIZE) {
        ball_dy = -ball_dy;
    }
    
    /* Colisão com paddles */
    if (ball_x <= PADDLE_W + 10 && ball_y + BALL_SIZE >= paddle1_y && ball_y <= paddle1_y + PADDLE_H) {
        ball_dx = -ball_dx;
        ball_x = PADDLE_W + 11;
    }
    if (ball_x >= SCREEN_WIDTH - PADDLE_W - BALL_SIZE - 10 && ball_y + BALL_SIZE >= paddle2_y && ball_y <= paddle2_y + PADDLE_H) {
        ball_dx = -ball_dx;
        ball_x = SCREEN_WIDTH - PADDLE_W - BALL_SIZE - 11;
    }
    
    /* Gol */
    if (ball_x < 0) {
        score2++;
        reset_ball();
    }
    if (ball_x > SCREEN_WIDTH) {
        score1++;
        reset_ball();
    }
}

static void draw(void) {
    /* Limpar */
    draw_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, COLOR_BLACK);
    
    /* Linha central */
    for (u32 i = 0; i < SCREEN_HEIGHT; i += 40) {
        draw_rect(SCREEN_WIDTH/2 - 2, i, 4, 20, COLOR_GRAY);
    }
    
    /* Paddles */
    draw_rect(10, paddle1_y, PADDLE_W, PADDLE_H, COLOR_WHITE);
    draw_rect(SCREEN_WIDTH - PADDLE_W - 10, paddle2_y, PADDLE_W, PADDLE_H, COLOR_WHITE);
    
    /* Bola */
    draw_rect(ball_x, ball_y, BALL_SIZE, BALL_SIZE, COLOR_WHITE);
    
    /* Placar */
    vesa_puts(SCREEN_WIDTH/2 - 100, 30, "P1 vs P2", COLOR_GRAY);
}

void _start(void) {
    while (1) {
        draw();
        update();
        
        for (volatile u32 i = 0; i < 300000; i++) {
            asm volatile("nop");
        }
    }
}
