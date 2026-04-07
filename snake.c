#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <windows.h>
#include <time.h>
#include <string.h>
#include <ctype.h>

#define WIDTH 60
#define HEIGHT 22
#define FRUIT_COUNT 3
#define MAX_RANK 5

#define KEY_UP    72
#define KEY_DOWN  80
#define KEY_LEFT  75
#define KEY_RIGHT 77

typedef struct Node {
    int x, y;
    struct Node *next;
} Node;

typedef struct {
    int x, y;
    int type;
} Fruit;

typedef struct {
    char nome[20];
    int score;
} Rank;

Node *head = NULL, *tail = NULL;
Fruit fruits[FRUIT_COUNT];
Rank ranking[MAX_RANK];

int dirX = 1, dirY = 0;
int score = 0;
int gameOver = 0;
int speed = 100;
int brazilMode = 0;
int secretIndex = 0;

HANDLE hConsole;

/* ================= UTIL ================= */

void setColor(int color) {
    SetConsoleTextAttribute(hConsole, color);
}

void gotoxy(int x, int y) {
    COORD c;
    c.X = x;
    c.Y = y;
    SetConsoleCursorPosition(hConsole, c);
}

void hideCursor() {
    CONSOLE_CURSOR_INFO ci;
    ci.dwSize = 1;
    ci.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &ci);
}

void clearScreen() {
    system("cls");
}

void waitAnyKey() {
    _getch();
}

void printAt(int x, int y, int color, const char *text) {
    setColor(color);
    gotoxy(x, y);
    printf("%s", text);
    setColor(7);
}

void centerText(int y, int color, const char *text) {
    int x = (WIDTH + 2 - (int)strlen(text)) / 2;
    if (x < 0) x = 0;
    printAt(x, y, color, text);
}

/* ================= RANKING ================= */

void init_ranking() {
    int i;
    for (i = 0; i < MAX_RANK; i++) {
        strcpy(ranking[i].nome, "---");
        ranking[i].score = 0;
    }
}

void load_ranking() {
    FILE *f = fopen("ranking.txt", "r");
    int i;

    if (!f) return;

    for (i = 0; i < MAX_RANK; i++) {
        if (fscanf(f, "%19s %d", ranking[i].nome, &ranking[i].score) != 2) {
            strcpy(ranking[i].nome, "---");
            ranking[i].score = 0;
        }
    }

    fclose(f);
}

void save_ranking() {
    FILE *f = fopen("ranking.txt", "w");
    int i;

    if (!f) return;

    for (i = 0; i < MAX_RANK; i++) {
        fprintf(f, "%s %d\n", ranking[i].nome, ranking[i].score);
    }

    fclose(f);
}

void update_ranking() {
    char nome[20];
    int i, j;

    printf("Digite seu nome: ");
    scanf("%19s", nome);

    for (i = 0; i < MAX_RANK; i++) {
        if (score > ranking[i].score) {
            for (j = MAX_RANK - 1; j > i; j--) {
                ranking[j] = ranking[j - 1];
            }
            strcpy(ranking[i].nome, nome);
            ranking[i].score = score;
            break;
        }
    }

    save_ranking();
}

/* ================= COBRA ================= */

void insert_head(int x, int y) {
    Node *n = (Node *)malloc(sizeof(Node));
    if (!n) return;

    n->x = x;
    n->y = y;
    n->next = head;
    head = n;

    if (!tail) tail = n;
}

void remove_tail() {
    Node *t;

    if (!head || !tail) return;
    if (head == tail) return;

    t = head;
    while (t->next != tail) {
        t = t->next;
    }

    free(tail);
    tail = t;
    tail->next = NULL;
}

void free_snake() {
    Node *t;

    while (head) {
        t = head;
        head = head->next;
        free(t);
    }

    head = NULL;
    tail = NULL;
}

int snake_on_position(int x, int y) {
    Node *t = head;
    while (t) {
        if (t->x == x && t->y == y) return 1;
        t = t->next;
    }
    return 0;
}

int collision(int x, int y) {
    Node *t;

    if (x <= 1 || x >= WIDTH || y <= 1 || y >= HEIGHT) return 1;

    t = head->next;
    while (t) {
        if (t->x == x && t->y == y) return 1;
        t = t->next;
    }

    return 0;
}

/* ================= FRUTAS ================= */

int fruit_on_position(int x, int y, int ignore) {
    int i;
    for (i = 0; i < FRUIT_COUNT; i++) {
        if (i != ignore && fruits[i].x == x && fruits[i].y == y) return 1;
    }
    return 0;
}

void draw_fruit(int i) {
    gotoxy(fruits[i].x, fruits[i].y);

    if (fruits[i].type == 0) {
        setColor(10);
        printf("*");
    } else if (fruits[i].type == 1) {
        setColor(14);
        printf("$");
    } else {
        setColor(13);
        printf("@");
    }

    setColor(7);
}

void generate_fruit(int i) {
    int ok = 0;

    while (!ok) {
        fruits[i].x = rand() % (WIDTH - 3) + 2;
        fruits[i].y = rand() % (HEIGHT - 3) + 2;
        fruits[i].type = rand() % 3;

        if (!snake_on_position(fruits[i].x, fruits[i].y) &&
            !fruit_on_position(fruits[i].x, fruits[i].y, i)) {
            ok = 1;
        }
    }

    draw_fruit(i);
}

void init_fruits() {
    int i;
    for (i = 0; i < FRUIT_COUNT; i++) {
        generate_fruit(i);
    }
}

/* ================= DESENHO ================= */

void draw_border() {
    int i;
    int borderColor = brazilMode ? 11 : 9;

    setColor(borderColor);

    for (i = 0; i <= WIDTH + 1; i++) {
        gotoxy(i, 0);          printf("%c", 219);
        gotoxy(i, 1);          printf("%c", 219);
        gotoxy(i, HEIGHT);     printf("%c", 219);
        gotoxy(i, HEIGHT + 1); printf("%c", 219);
    }

    for (i = 0; i <= HEIGHT + 1; i++) {
        gotoxy(0, i);          printf("%c", 219);
        gotoxy(1, i);          printf("%c", 219);
        gotoxy(WIDTH, i);      printf("%c", 219);
        gotoxy(WIDTH + 1, i);  printf("%c", 219);
    }

    setColor(7);
}

void draw_snake() {
    Node *t = head;
    int part = 0;

    while (t) {
        gotoxy(t->x, t->y);

        if (!brazilMode) {
            if (part == 0) {
                setColor(12 | FOREGROUND_INTENSITY);
                printf("%c", 219);
            } else {
                setColor(12);
                printf("%c", 178);
            }
        } else {
            if (part == 0) {
                setColor(10 | FOREGROUND_INTENSITY);
                printf("%c", 219);
            } else if (part % 3 == 1) {
                setColor(14 | FOREGROUND_INTENSITY);
                printf("%c", 178);
            } else if (part % 3 == 2) {
                setColor(9 | FOREGROUND_INTENSITY);
                printf("%c", 178);
            } else {
                setColor(10);
                printf("%c", 178);
            }
        }

        t = t->next;
        part++;
    }

    setColor(7);
}

void clear_cell(int x, int y) {
    gotoxy(x, y);
    printf(" ");
}

void draw_hud() {
    setColor(11);
    gotoxy(2, HEIGHT + 3);
    printf("SCORE: %-5d", score);

    setColor(15);
    gotoxy(18, HEIGHT + 3);
    printf("CONTROLES: SETAS / WASD / P");

    if (brazilMode) {
        setColor(14);
        gotoxy(47, HEIGHT + 3);
        printf("MODO BRASIL");
    } else {
        gotoxy(47, HEIGHT + 3);
        printf("            ");
    }

    setColor(7);
}

void draw_title_art() {
    clearScreen();

    centerText(2, 14, "  _____ _   _    _    _  __ _____ ");
    centerText(3, 10, " / ____| \\ | |  / \\  | |/ // ____|");
    centerText(4, 11, "| (___ |  \\| | / _ \\ | ' /| |__   ");
    centerText(5, 14, " \\___ \\| . ` |/ ___ \\|  < |  __|  ");
    centerText(6, 10, " ____) | |\\  /_/   \\_\\ . \\| |____ ");
    centerText(7, 11, "|_____/|_| \\_|       |_|\\_\\______|");
}

void draw_menu_frame() {
    int left = 10;
    int right = 52;
    int top = 9;
    int bottom = 20;
    int i;

    setColor(13);

    gotoxy(left, top); printf("%c", 201);
    gotoxy(right, top); printf("%c", 187);
    gotoxy(left, bottom); printf("%c", 200);
    gotoxy(right, bottom); printf("%c", 188);

    for (i = left + 1; i < right; i++) {
        gotoxy(i, top); printf("%c", 205);
        gotoxy(i, bottom); printf("%c", 205);
    }

    for (i = top + 1; i < bottom; i++) {
        gotoxy(left, i); printf("%c", 186);
        gotoxy(right, i); printf("%c", 186);
    }

    setColor(9);
    for (i = left + 2; i < right - 1; i++) {
        gotoxy(i, top + 2); printf("%c", 196);
    }

    setColor(7);
}

/* ================= TELAS ================= */

void show_ranking() {
    int i;
    char line[80];

    draw_title_art();
    draw_menu_frame();

    centerText(11, 14, "TOP 5 RECORDES");

    for (i = 0; i < MAX_RANK; i++) {
        sprintf(line, "%d. %-12s %5d", i + 1, ranking[i].nome, ranking[i].score);
        centerText(13 + i, 15, line);
    }

    centerText(19, 8, "Pressione qualquer tecla para voltar");
    waitAnyKey();
}

int choose_speed() {
    int op;

    while (1) {
        draw_title_art();
        draw_menu_frame();

        centerText(11, 14, "ESCOLHA A DIFICULDADE");
        centerText(13, 10, "[1] FACIL");
        centerText(14, 14, "[2] MEDIO");
        centerText(15, 12, "[3] DIFICIL");
        centerText(17, 15, "Opcao: ");

        gotoxy((WIDTH + 2) / 2 + 4, 17);
        scanf("%d", &op);

        if (op == 1) return 140;
        if (op == 2) return 100;
        if (op == 3) return 65;
    }
}

void game_over_screen() {
    char line[60];

    clearScreen();

    centerText(4, 12, "  _____                         ____                 ");
    centerText(5, 14, " / ____|                       / __ \\                ");
    centerText(6, 12, "| |  __  __ _ _ __ ___   ___  | |  | |_   _____ _ __ ");
    centerText(7, 14, "| | |_ |/ _` | '_ ` _ \\ / _ \\ | |  | \\ \\ / / _ \\ '__|");
    centerText(8, 12, "| |__| | (_| | | | | | |  __/ | |__| |\\ V /  __/ |   ");
    centerText(9, 14, " \\_____|\\__,_|_| |_| |_|\\___|  \\____/  \\_/ \\___|_|   ");

    sprintf(line, "PONTUACAO FINAL: %d", score);
    centerText(12, 15, line);

    gotoxy(20, 15);
    setColor(15);
    update_ranking();
    setColor(7);

    centerText(18, 8, "Pressione qualquer tecla para voltar ao menu");
    waitAnyKey();
}

int menu_principal() {
    int op;

    while (1) {
        draw_title_art();
        draw_menu_frame();

        centerText(11, 11, "==============================");
        centerText(12, 14, "MENU PRINCIPAL");
        centerText(13, 11, "==============================");
        centerText(15, 15, "[1] JOGAR");
        centerText(16, 15, "[2] RANKING");
        centerText(17, 15, "[3] SAIR");
        centerText(19, 10, "Escolha: ");

        gotoxy((WIDTH + 2) / 2 + 5, 19);
        scanf("%d", &op);

        if (op >= 1 && op <= 3) return op;
    }
}

/* ================= EASTER EGG ================= */

void show_brazil_message() {
    setColor(10 | FOREGROUND_INTENSITY);
    gotoxy(18, HEIGHT / 2);
    printf("MODO BRASIL ATIVADO!");
    setColor(14 | FOREGROUND_INTENSITY);
    gotoxy(19, HEIGHT / 2 + 1);
    printf("VERDE  AMARELO  AZUL");
    setColor(7);
    Sleep(900);
    gotoxy(18, HEIGHT / 2);
    printf("                     ");
    gotoxy(19, HEIGHT / 2 + 1);
    printf("                     ");
    draw_hud();
}

void process_secret_key(int key) {
    const char *secret = "BRASIL";
    char c = (char)toupper(key);

    if (c == secret[secretIndex]) {
        secretIndex++;
        if (secret[secretIndex] == '\0') {
            brazilMode = 1;
            secretIndex = 0;
            draw_border();
            show_brazil_message();
        }
    } else {
        if (c == secret[0]) {
            secretIndex = 1;
        } else {
            secretIndex = 0;
        }
    }
}

/* ================= JOGO ================= */

void reset_game() {
    free_snake();

    insert_head(WIDTH / 2 - 2, HEIGHT / 2);
    insert_head(WIDTH / 2 - 1, HEIGHT / 2);
    insert_head(WIDTH / 2, HEIGHT / 2);

    dirX = 1;
    dirY = 0;
    score = 0;
    gameOver = 0;
    brazilMode = 0;
    secretIndex = 0;

    clearScreen();
    draw_border();
    init_fruits();
    draw_snake();
    draw_hud();
}

void pause_game() {
    centerText(HEIGHT / 2, 14, "PAUSADO - pressione qualquer tecla");
    waitAnyKey();

    gotoxy(10, HEIGHT / 2);
    printf("                                        ");
    draw_hud();
}

void input() {
    if (_kbhit()) {
        int key = _getch();

        if (key == 'p' || key == 'P') {
            pause_game();
            return;
        }

        if (key == 224) {
            key = _getch();

            if (key == KEY_UP && dirY != 1)     { dirX = 0;  dirY = -1; }
            if (key == KEY_DOWN && dirY != -1)  { dirX = 0;  dirY = 1; }
            if (key == KEY_LEFT && dirX != 1)   { dirX = -1; dirY = 0; }
            if (key == KEY_RIGHT && dirX != -1) { dirX = 1;  dirY = 0; }
        } else {
            process_secret_key(key);

            if ((key == 'w' || key == 'W') && dirY != 1)   { dirX = 0;  dirY = -1; }
            if ((key == 's' || key == 'S') && dirY != -1)  { dirX = 0;  dirY = 1; }
            if ((key == 'a' || key == 'A') && dirX != 1)   { dirX = -1; dirY = 0; }
            if ((key == 'd' || key == 'D') && dirX != -1)  { dirX = 1;  dirY = 0; }
        }
    }
}

void update() {
    int newX, newY;
    int ate = 0;
    int i;
    int oldTailX = 0, oldTailY = 0;

    if (!head) return;

    newX = head->x + dirX;
    newY = head->y + dirY;

    if (collision(newX, newY)) {
        gameOver = 1;
        return;
    }

    if (tail) {
        oldTailX = tail->x;
        oldTailY = tail->y;
    }

    insert_head(newX, newY);

    for (i = 0; i < FRUIT_COUNT; i++) {
        if (newX == fruits[i].x && newY == fruits[i].y) {
            if (fruits[i].type == 0) score += 10;
            else if (fruits[i].type == 1) score += 20;
            else score += 30;

            generate_fruit(i);
            ate = 1;
        }
    }

    if (!ate) {
        remove_tail();
        clear_cell(oldTailX, oldTailY);
    }

    draw_snake();
    draw_hud();
}

/* ================= MAIN ================= */

int main() {
    int opcao;

    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    hideCursor();
    srand((unsigned int)time(NULL));

    init_ranking();
    load_ranking();

    while (1) {
        opcao = menu_principal();

        if (opcao == 3) {
            clearScreen();
            break;
        }

        if (opcao == 2) {
            show_ranking();
            continue;
        }

        speed = choose_speed();
        reset_game();

        while (!gameOver) {
            input();
            update();
            Sleep(speed);
        }

        game_over_screen();
    }

    return 0;
}