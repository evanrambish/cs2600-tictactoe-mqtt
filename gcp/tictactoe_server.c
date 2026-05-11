#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <mosquitto.h>

#define MOVE_TOPIC "tictactoe/move"
#define STATUS_TOPIC "tictactoe/status"
#define CONTROL_TOPIC "tictactoe/control"

char board[3][3];
char current_player = 'X';
int game_over = 0;
int mode = 0; // 0 = no mode, 1 = one player, 2 = two player

void init_board() {
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            board[r][c] = ' ';

    current_player = 'X';
    game_over = 0;
}

char cell(int r, int c) {
    return board[r][c] == ' ' ? '-' : board[r][c];
}

void board_to_string(char *out) {
    sprintf(out,
        "Mode:%d Board:%c%c%c/%c%c%c/%c%c%c Turn:%c",
        mode,
        cell(0,0), cell(0,1), cell(0,2),
        cell(1,0), cell(1,1), cell(1,2),
        cell(2,0), cell(2,1), cell(2,2),
        current_player
    );
}

void print_pretty_board(const char *msg) {
    printf("\033[2J\033[H");
    printf("=================================\n");
    printf("        TIC-TAC-TOE MQTT\n");
    printf("=================================\n\n");

    printf("Status: %s\n", msg);

    if (mode == 0) printf("Mode:   Waiting for laptop\n");
    if (mode == 1) printf("Mode:   1 Player: Laptop X vs Bash AI O\n");
    if (mode == 2) printf("Mode:   2 Player: Laptop X vs ESP32 O\n");

    printf("Turn:   %c\n\n", current_player);

    printf("        A     B     C\n");
    printf("     +-----+-----+-----+\n");
    printf("  1  |  %c  |  %c  |  %c  |\n", cell(0,0), cell(0,1), cell(0,2));
    printf("     +-----+-----+-----+\n");
    printf("  2  |  %c  |  %c  |  %c  |\n", cell(1,0), cell(1,1), cell(1,2));
    printf("     +-----+-----+-----+\n");
    printf("  3  |  %c  |  %c  |  %c  |\n", cell(2,0), cell(2,1), cell(2,2));
    printf("     +-----+-----+-----+\n\n");

    printf("Control examples:\n");
    printf("  mosquitto_pub -h localhost -t tictactoe/control -m \"mode:1\"\n");
    printf("  mosquitto_pub -h localhost -t tictactoe/control -m \"mode:2\"\n");
    printf("  mosquitto_pub -h localhost -t tictactoe/control -m \"reset\"\n\n");

    printf("Move examples:\n");
    printf("  mosquitto_pub -h localhost -t tictactoe/move -m \"X:A1\"\n");
    printf("  mosquitto_pub -h localhost -t tictactoe/move -m \"O:B2\"\n\n");

    fflush(stdout);
}

int parse_move(const char *move, int *row, int *col) {
    if (strlen(move) < 2) return 0;

    char letter = toupper(move[0]);
    char number = move[1];

    if (letter < 'A' || letter > 'C') return 0;
    if (number < '1' || number > '3') return 0;

    *col = letter - 'A';
    *row = number - '1';
    return 1;
}

int check_winner(char p) {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == p && board[i][1] == p && board[i][2] == p) return 1;
        if (board[0][i] == p && board[1][i] == p && board[2][i] == p) return 1;
    }

    if (board[0][0] == p && board[1][1] == p && board[2][2] == p) return 1;
    if (board[0][2] == p && board[1][1] == p && board[2][0] == p) return 1;

    return 0;
}

int board_full() {
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            if (board[r][c] == ' ')
                return 0;

    return 1;
}

void publish_status(struct mosquitto *mosq, const char *extra_msg) {
    char status[256];
    char board_text[128];

    board_to_string(board_text);
    snprintf(status, sizeof(status), "%s | %s", extra_msg, board_text);

    print_pretty_board(extra_msg);

    mosquitto_publish(mosq, NULL, STATUS_TOPIC, strlen(status), status, 0, true);
}

void handle_control(struct mosquitto *mosq, const char *payload) {
    if (strcmp(payload, "mode:1") == 0) {
        mode = 1;
        init_board();
        publish_status(mosq, "Mode selected: 1 player");
    }
    else if (strcmp(payload, "mode:2") == 0) {
        mode = 2;
        init_board();
        publish_status(mosq, "Mode selected: 2 player");
    }
    else if (strcmp(payload, "reset") == 0) {
        init_board();
        publish_status(mosq, "Game reset");
    }
    else {
        publish_status(mosq, "Unknown control command");
    }
}

void handle_move(struct mosquitto *mosq, const char *payload) {
    char player;
    char move[10];
    int row, col;

    if (mode == 0) {
        publish_status(mosq, "Waiting for laptop mode selection");
        return;
    }

    if (game_over) {
        publish_status(mosq, "Game already over");
        return;
    }

    if (sscanf(payload, "%c:%9s", &player, move) != 2) {
        publish_status(mosq, "Invalid format");
        return;
    }

    player = toupper(player);

    if (mode == 1 && player == 'O') {
        // Bash AI is allowed to play O
    }
    else if (mode == 2 && player == 'O') {
        // ESP32 is allowed to play O
    }
    else if (player == 'X') {
        // Laptop is allowed to play X
    }
    else {
        publish_status(mosq, "Invalid player for mode");
        return;
    }

    if (player != current_player) {
        publish_status(mosq, "Wrong player turn");
        return;
    }

    if (!parse_move(move, &row, &col)) {
        publish_status(mosq, "Invalid move");
        return;
    }

    if (board[row][col] != ' ') {
        publish_status(mosq, "Space taken");
        return;
    }

    board[row][col] = current_player;

    if (check_winner(current_player)) {
        char win_msg[50];
        snprintf(win_msg, sizeof(win_msg), "Player %c wins", current_player);
        game_over = 1;
        publish_status(mosq, win_msg);
        return;
    }

    if (board_full()) {
        game_over = 1;
        publish_status(mosq, "Draw");
        return;
    }

    current_player = current_player == 'X' ? 'O' : 'X';
    publish_status(mosq, "Move accepted");
}

void on_connect(struct mosquitto *mosq, void *obj, int rc) {
    if (rc == 0) {
        mosquitto_subscribe(mosq, NULL, MOVE_TOPIC, 0);
        mosquitto_subscribe(mosq, NULL, CONTROL_TOPIC, 0);
        publish_status(mosq, "Waiting for laptop mode selection");
    } else {
        printf("Failed to connect. Code: %d\n", rc);
    }
}

void on_message(struct mosquitto *mosq, void *obj, const struct mosquitto_message *msg) {
    char payload[100];

    memset(payload, 0, sizeof(payload));
    strncpy(payload, (char *)msg->payload, sizeof(payload) - 1);

    if (strcmp(msg->topic, CONTROL_TOPIC) == 0) {
        handle_control(mosq, payload);
    }
    else if (strcmp(msg->topic, MOVE_TOPIC) == 0) {
        handle_move(mosq, payload);
    }
}

int main() {
    struct mosquitto *mosq;

    init_board();
    mosquitto_lib_init();

    mosq = mosquitto_new("tictactoe_server", true, NULL);
    if (!mosq) {
        printf("Failed to create Mosquitto client.\n");
        return 1;
    }

    mosquitto_connect_callback_set(mosq, on_connect);
    mosquitto_message_callback_set(mosq, on_message);

    if (mosquitto_connect(mosq, "localhost", 1883, 60) != MOSQ_ERR_SUCCESS) {
        printf("Could not connect to MQTT broker.\n");
        return 1;
    }

    mosquitto_loop_forever(mosq, -1, 1);

    mosquitto_destroy(mosq);
    mosquitto_lib_cleanup();

    return 0;
}