#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <mosquitto.h>

#define STATUS_TOPIC "tictactoe/status"
#define MOVE_TOPIC "tictactoe/move"
#define CONTROL_TOPIC "tictactoe/control"

char server_ip[64] = "evanrambishcs2600.duckdns.org";
char status_msg[256] = "Not connected";
char board_text[16] = "---/---/---";
char turn_char = 'X';
int mode = 0;
bool connected = false;
bool game_over = false;

struct mosquitto *mosq = NULL;

void parse_status(const char *msg) {
    strncpy(status_msg, msg, sizeof(status_msg) - 1);
    status_msg[sizeof(status_msg) - 1] = '\0';

    char *m = strstr(msg, "Mode:");
    char *b = strstr(msg, "Board:");
    char *t = strstr(msg, "Turn:");

    if (m) mode = atoi(m + 5);

    if (b) {
        strncpy(board_text, b + 6, 11);
        board_text[11] = '\0';
    }

    if (t) turn_char = *(t + 5);

    if (strstr(msg, "wins") || strstr(msg, "Draw")) game_over = true;
    if (strstr(msg, "Game reset") || strstr(msg, "Mode selected")) game_over = false;
}

void on_connect(struct mosquitto *m, void *obj, int rc) {
    if (rc == 0) {
        connected = true;
        mosquitto_subscribe(m, NULL, STATUS_TOPIC, 0);
    } else {
        connected = false;
    }
}

void on_message(struct mosquitto *m, void *obj, const struct mosquitto_message *msg) {
    char payload[256];
    memset(payload, 0, sizeof(payload));
    strncpy(payload, (char *)msg->payload, sizeof(payload) - 1);
    parse_status(payload);
}

void publish_control(const char *cmd) {
    if (connected) {
        mosquitto_publish(mosq, NULL, CONTROL_TOPIC, strlen(cmd), cmd, 0, false);
    }
}

void publish_move(const char *move) {
    if (connected && mode != 0 && turn_char == 'X' && !game_over) {
        char msg[16];
        snprintf(msg, sizeof(msg), "X:%s", move);
        mosquitto_publish(mosq, NULL, MOVE_TOPIC, strlen(msg), msg, 0, false);
    }
}

char get_cell(int r, int c) {
    int idx = r * 4 + c;
    char ch = board_text[idx];
    return (ch == '-') ? ' ' : ch;
}

const char *to_move(int r, int c) {
    static char move[3];
    move[0] = 'A' + c;
    move[1] = '1' + r;
    move[2] = '\0';
    return move;
}

bool button(Rectangle rec, const char *text) {
    Vector2 mouse = GetMousePosition();
    bool hover = CheckCollisionPointRec(mouse, rec);

    DrawRectangleRec(rec, hover ? LIGHTGRAY : RAYWHITE);
    DrawRectangleLinesEx(rec, 2, BLACK);

    int w = MeasureText(text, 20);
    DrawText(text, rec.x + rec.width / 2 - w / 2,
             rec.y + rec.height / 2 - 10, 20, BLACK);

    return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

int main() {
    InitWindow(950, 700, "TicTacToe MQTT Laptop");
    SetTargetFPS(60);

    mosquitto_lib_init();
    mosq = mosquitto_new("laptop_client", true, NULL);
    mosquitto_connect_callback_set(mosq, on_connect);
    mosquitto_message_callback_set(mosq, on_message);

    while (!WindowShouldClose()) {
        mosquitto_loop(mosq, 0, 1);

        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawText("TicTacToe MQTT Laptop", 280, 20, 30, BLACK);

        DrawText("Server:", 50, 80, 20, BLACK);
        DrawRectangleLines(140, 75, 360, 35, BLACK);
        DrawText(server_ip, 150, 82, 18, DARKBLUE);

        if (!connected) {
            if (button((Rectangle){530, 75, 120, 35}, "Connect")) {
                mosquitto_connect(mosq, server_ip, 1883, 60);
            }
        } else {
            DrawText("Connected", 530, 82, 20, DARKGREEN);
        }

        if (button((Rectangle){50, 140, 140, 40}, "1 Player")) {
            publish_control("mode:1");
        }

        if (button((Rectangle){210, 140, 140, 40}, "2 Player")) {
            publish_control("mode:2");
        }

        if (button((Rectangle){370, 140, 120, 40}, "Reset")) {
            publish_control("reset");
        }

        DrawText(mode == 1 ? "Mode 1: Laptop vs Bash AI" :
                 mode == 2 ? "Mode 2: Laptop vs ESP32" :
                 "Waiting for mode selection",
                 50, 205, 20, BLACK);

        DrawText(turn_char == 'X' ? "Turn: Laptop (X)" : "Turn: Opponent (O)",
                 50, 235, 20, BLACK);

        if (game_over) {
            DrawText("Game Over", 50, 265, 24, RED);
        }

        int startX = 320;
        int startY = 300;
        int size = 100;

        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                Rectangle cell = {startX + c * size, startY + r * size, size, size};
                Vector2 mouse = GetMousePosition();
                bool hover = CheckCollisionPointRec(mouse, cell);

                DrawRectangleRec(cell, hover ? LIGHTGRAY : WHITE);
                DrawRectangleLinesEx(cell, 3, BLACK);

                char ch = get_cell(r, c);
                if (ch != ' ') {
                    char s[2] = {ch, '\0'};
                    DrawText(s, cell.x + 35, cell.y + 20, 60,
                             ch == 'X' ? RED : BLUE);
                }

                if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    publish_move(to_move(r, c));
                }
            }
        }

        DrawText("Status:", 50, 620, 20, BLACK);
        DrawText(status_msg, 130, 620, 18, DARKGRAY);

        EndDrawing();
    }

    mosquitto_destroy(mosq);
    mosquitto_lib_cleanup();
    CloseWindow();

    return 0;
}
