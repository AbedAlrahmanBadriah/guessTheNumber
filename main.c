
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <signal.h>

#define BUFFER_SIZE 1024

int sock_fd;
int* playerSockets;
char** messagesQueue;
int maxPlayers;

void handle_sigint(int signal){

    for(int i = 0; i< maxPlayers; i++){
        if(playerSockets[i] != 0){
            close(playerSockets[i]);
            free(messagesQueue[i]);
        }
    }

    close(sock_fd);
    free(playerSockets);
    free(messagesQueue);
    exit(0);
}

void message_queue(int playerIndex, char* message){
    if(messagesQueue[playerIndex] == NULL){
        messagesQueue[playerIndex] = (char*) malloc(BUFFER_SIZE);
        if (messagesQueue[playerIndex] == NULL) {
            perror("Memory allocation failed");
            exit(EXIT_FAILURE);
        }
        messagesQueue[playerIndex][0] = '\0';
    }

    snprintf(messagesQueue[playerIndex] + strlen(messagesQueue[playerIndex]),
             BUFFER_SIZE - strlen(messagesQueue[playerIndex]) - 1,
             "%s", message);
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: ./server <port> <seed> <max-number-of-players>\n");
        exit(EXIT_FAILURE);
    }
    int port = atoi(argv[1]);
    int seed = atoi(argv[2]);
    maxPlayers = atoi(argv[3]);

    if (port < 1 || port > 65535 || maxPlayers < 2) {
        fprintf(stderr, "Usage: ./server <port> <seed> <max-number-of-players>\n");
        exit(EXIT_FAILURE);
    }

    srand(seed);
    int numberToGuess = (rand() % 100) + 1;

    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("failed to create a Socket");
        exit(EXIT_FAILURE);
    }

    signal(SIGINT, handle_sigint);

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(port);

    if (bind(sock_fd, (struct sockaddr *) &server, sizeof(server)) < 0) {
        perror("failed to Bind");
        exit(EXIT_FAILURE);
    }

    if (listen(sock_fd, maxPlayers) < 0) {
        perror("failed to Listen");
        exit(EXIT_FAILURE);
    }

    playerSockets = (int*)malloc(sizeof(int) * maxPlayers);
    messagesQueue = (char**)malloc(sizeof(char*)*maxPlayers);
    if(playerSockets == NULL || messagesQueue == NULL){
        perror("memory allocation faild!");
        exit(EXIT_FAILURE);
    }
    memset(playerSockets, 0, sizeof(int) * maxPlayers);
    memset(messagesQueue, 0, sizeof(char*) * maxPlayers);

    fd_set read_fds, write_fds, master_fds;
    FD_ZERO(&master_fds);
    FD_SET(sock_fd, &master_fds);
    int max_fd = sock_fd;
    while (1) {
        read_fds = master_fds;
        FD_ZERO(&write_fds);

        for(int i = 0; i < maxPlayers; i++){
            if(playerSockets[i] != 0 && messagesQueue[i] != NULL && messagesQueue[i][0] != '\0'){
                FD_SET(playerSockets[i], &write_fds);
            }
        }

        if (select(max_fd + 1, &read_fds, &write_fds, NULL, NULL) < 0) {
            perror("failed to select");
            exit(EXIT_FAILURE);
        }

        if (FD_ISSET(sock_fd, &read_fds)) {
            int newPlayer_socket = accept(sock_fd, NULL, NULL);
            if (newPlayer_socket < 0) {
                perror("failed to Accept");
                continue;
            }
            printf("Server is ready to read from welcome socket %d\n", sock_fd);

            int players_id = -1;
            for (int i = 0; i < maxPlayers; i++) {
                if (playerSockets[i] == 0) {
                    playerSockets[i] = newPlayer_socket;
                    players_id = i + 1;
                    if(messagesQueue[i] == NULL) {
                        messagesQueue[i] = (char *) malloc(BUFFER_SIZE);
                        messagesQueue[i][0] = '\0';
                    }
                    break;
                }
            }

            if(players_id == -1){
                printf("Server full: rejecting new connection on socket %d\n", newPlayer_socket);
                close(newPlayer_socket);
                continue;
            }

            FD_SET(newPlayer_socket, &master_fds);
            if(newPlayer_socket > max_fd){
                max_fd = newPlayer_socket;
            }

            char welcome_message[256];
            snprintf(welcome_message, sizeof(welcome_message),
                     "Welcome to the game, your id is %d\n", players_id);
            message_queue(players_id - 1, welcome_message);

            char joined_message[256];
            snprintf(joined_message, sizeof(joined_message),
                     "Player %d joined the game\n", players_id);
            for(int i=0; i< maxPlayers; i++){
                if(playerSockets[i] != 0 && playerSockets[i] != newPlayer_socket){
                    message_queue(i, joined_message);
                }
            }
        }

        for(int i = 0; i < maxPlayers; i++){
                if(playerSockets[i] != 0 && FD_ISSET(playerSockets[i], &read_fds)) {
                    printf("Server is ready to read from player %d on socket %d\n", i + 1, playerSockets[i]);
                    char buffer[256];
                    memset(buffer, 0, sizeof(buffer));
                    int bytes_to_read = recv(playerSockets[i], buffer, sizeof(buffer) - 1, 0);

                    if (bytes_to_read <= 0) {

                        char disconnect_msg[256];
                        snprintf(disconnect_msg, sizeof(disconnect_msg), "Player %d disconnected\n", i + 1);
                        for (int j = 0; j < maxPlayers; j++) {
                            if (playerSockets[j] != 0 && j != i) {
                                message_queue(j, disconnect_msg);
                                FD_SET(playerSockets[j], &write_fds);
                            }
                        }
                        close(playerSockets[i]);
                        FD_CLR(playerSockets[i], &master_fds);
                        free(messagesQueue[i]);
                        messagesQueue[i] = NULL;
                        playerSockets[i] = 0;
                        continue;
                    }

                     int player_guess = atoi(buffer);
                    char guess_message[256];
                    snprintf(guess_message, sizeof(guess_message), "Player %d guessed %d\n", i + 1, player_guess);
                    for (int j = 0; j < maxPlayers; j++) {
                        if (playerSockets[j] != 0 ) {
                            message_queue(j, guess_message);
                            FD_SET(playerSockets[j], &write_fds);
                        }
                    }

                    if (player_guess == numberToGuess) {
                        char winning_message[256];
                        snprintf(winning_message, sizeof(winning_message), "Player %d wins\nThe correct number is %d\n", i + 1, numberToGuess);
                        for (int j = 0; j < maxPlayers; j++) {
                            if (playerSockets[j] != 0) {
                                message_queue(j, winning_message);
                                FD_SET(playerSockets[j], &write_fds);
                            }
                        }

                        for(int j = 0; j < maxPlayers; j++){
                            if(playerSockets[j] != 0 && FD_ISSET(playerSockets[j], &write_fds)){
                                send(playerSockets[j], messagesQueue[j], strlen(messagesQueue[j]), 0);
                                messagesQueue[j][0] = '\0';
                            }
                        }
                        for (int j = 0; j < maxPlayers; j++) {
                            if (playerSockets[j] != 0) {
                                FD_CLR(playerSockets[j], &master_fds);
                                close(playerSockets[j]);
                                free(messagesQueue[j]);
                                messagesQueue[j] = NULL;
                                playerSockets[j] = 0;
                            }
                        }

                        numberToGuess = (rand() % 100) + 1;

                    } else {
                        char missed_message[256];
                        snprintf(missed_message, sizeof(missed_message), "The guess %d is too %s\n", player_guess, (player_guess < numberToGuess) ? "low" : "high");
                        for(int j = 0; j < maxPlayers; j++) {
                            if(playerSockets[j] != 0) {
                                message_queue(j, missed_message);
                                FD_SET(playerSockets[j], &write_fds);
                            }
                        }
                    }
                }
                if (playerSockets[i] != 0 && FD_ISSET(playerSockets[i], &write_fds) && messagesQueue[i][0] != '\0') {
                    printf("Server is ready to write to player %d on socket %d\n", i + 1, playerSockets[i]);
                    send(playerSockets[i], messagesQueue[i], strlen(messagesQueue[i]), 0);
                    messagesQueue[i][0] = '\0';

                    if (strlen(messagesQueue[i]) == 0) {
                        FD_CLR(playerSockets[i], &write_fds);
                    }

                }




        }
    }
    free(playerSockets);
    free(messagesQueue);
}
//test
