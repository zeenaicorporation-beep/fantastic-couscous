/* ============================================================================
 * Kerkil OS - Snake Game (snake.c)
 * ============================================================================
 * Jogo da cobrinha clássico
 * ============================================================================
 */

typedef unsigned char u8;
typedef unsigned int u32;

#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 768
#define CELL_SIZE 20
#define GRID_W (SCREEN_WIDTH / CELL_SIZE)
#define GRID_H (SCREEN_HEIGHT / CELL_SIZE)

#define MAX_SNAKE 500

/* Cores */
#define COLOR_BLACK     0xFF000000
#define COLOR_GREEN     0xFF00FF00
#define COLOR_RED       0xFFFF0000
#define COLOR_WHITE     0xFFFFFFFF
#define COLOR_YELLOW    0xFFFFFF00

extern void vesa_putpixel(u32 x, u32 y, u32 color);
extern void vesa_fillrect(u32 x, u32 y, u32 w, u32 h, u32 color);
extern void vesa_puts(u32 x, u32 y, const char* str, u32 color);

static u8 snake_x[MAX_SNAKE];
static u8 snake_y[MAX_SNAKE];
static u32 snake_len = 3;
static u32 food_x, food_y;
static s8 dir_x = 1, dir_y = 0;
static u32 score = 0;

static void put_pixel(u32 x, u32 y, u32 color) {
    if (x < SCREEN_WIDTH && y < SCREEN_HEIGHT)
        vesa_putpixel(x, y, color);
}

static void draw_rect(u32 x, u32 y, u32 w, u32 h, u32 color) {
    vesa_fillrect(x, y, w, h, color);
}

static void spawn_food(void) {
    food_x = (u8)(5 + (score % (GRID_W - 10)));
    food_y = (u8)(5 + (score % (GRID_H - 10)));
}

static void game_over(void) {
    draw_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, COLOR_BLACK);
    vesa_puts(350, 300, "GAME OVER!", COLOR_RED);
    
    char score_str[32];
    score_str[0] = 'P'; score_str[1] = 'o'; score_str[2] = 'n'; score_str[3] = 't'; 
    score_str[4] = 'o'; score_str[5] = 's'; score_str[6] = ':'; score_str[7] = ' ';
    score_str[8] = '0' + (score / 100);
    score_str[9] = '0' + ((score / 10) % 10);
    score_str[10] = '0' + (score % 10);
    score_str[11] = '\0';
    vesa_puts(350, 350, score_str, COLOR_WHITE);
    
    while (1) { asm volatile("hlt"); }
}

static void update(void) {
    /* Mover cobra */
    for (u32 i = snake_len - 1; i > 0; i--) {
        snake_x[i] = snake_x[i-1];
        snake_y[i] = snake_y[i-1];
    }
    
    snake_x[0] += dir_x;
    snake_y[0] += dir_y;
    
    /* Colisão com paredes */
    if (snake_x[0] >= GRID_W || snake_y[0] >= GRID_H) {
        game_over();
    }
    
    /* Colisão com comida */
    if (snake_x[0] == food_x && snake_y[0] == food_y) {
        snake_len++;
        score += 10;
        spawn_food();
    }
    
    /* Colisão com próprio corpo */
    for (u32 i = 1; i < snake_len; i++) {
        if (snake_x[0] == snake_x[i] && snake_y[0] == snake_y[i]) {
            game_over();
        }
    }
}

static void draw(void) {
    /* Limpar tela */
    draw_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, COLOR_BLACK);
    
    /* Desenhar comida */
    draw_rect(food_x * CELL_SIZE, food_y * CELL_SIZE, CELL_SIZE, CELL_SIZE, COLOR_RED);
    
    /* Desenhar cobra */
    for (u32 i = 0; i < snake_len; i++) {
        u32 color = (i == 0) ? COLOR_YELLOW : COLOR_GREEN;
        draw_rect(snake_x[i] * CELL_SIZE, snake_y[i] * CELL_SIZE, CELL_SIZE - 1, CELL_SIZE - 1, color);
    }
    
    /* Desenhar pontuação */
    vesa_puts(10, 10, "Score: ", COLOR_WHITE);
}

void _start(void) {
    /* Inicializar cobra */
    snake_x[0] = 5; snake_y[0] = 5;
    snake_x[1] = 4; snake_y[1] = 5;
    snake_x[2] = 3; snake_y[2] = 5;
    
    spawn_food();
    
    while (1) {
        draw();
        update();
        
        /* Delay simples */
        for (volatile u32 i = 0; i < 500000; i++) {
            asm volatile("nop");
        }
    }
}
