//#include <stdio.h>
//#include <stdlib.h>
//#include <string.h>
//#include <unistd.h>
//#include <arpa/inet.h>
//#include <sys/types.h>
//#include <sys/socket.h>
//#include <sys/select.h>
//#include <signal.h>
//
//int sock_fd;
//int* playerSockets;
//int maxPlayers;
//
//void handle_sigint(int signal){
//
//    for(int i = 0; i< maxPlayers; i++){
//        if(playerSockets[i] != 0){
//            close(playerSockets[i]);
//        }
//    }
//
//    close(sock_fd);
//
//    free(playerSockets);
//    exit(0);
//}
//
//
//
//int main(int argc, char* argv[]) {
//    if (argc != 4) {
//        fprintf(stderr, "Usage: ./server <port> <seed> <max-number-of-players>\n");
//        exit(EXIT_FAILURE);
//    }
//    int port = atoi(argv[1]);
//    int seed = atoi(argv[2]);
//    maxPlayers = atoi(argv[3]);
//
//    if (port < 1 || port > 65535 || maxPlayers < 2) {
//        fprintf(stderr, "Usage: ./server <port> <seed> <max-number-of-players>\n");
//        exit(EXIT_FAILURE);
//    }
//    srand(seed);
//    int numberToGuess = (rand() % 100) + 1;
//
//     sock_fd = socket(AF_INET, SOCK_STREAM, 0);
//    if (sock_fd < 0) {
//        perror("failed to create a Socket");
//        exit(EXIT_FAILURE);
//    }
//    signal(SIGINT, handle_sigint);
//
//    struct sockaddr_in server;
//    memset(&server, 0, sizeof(server));
//    server.sin_family = AF_INET;
//    server.sin_addr.s_addr = INADDR_ANY;
//    server.sin_port = htons(port);
//
//    if (bind(sock_fd, (struct sockaddr *) &server, sizeof(server)) < 0) {
//        perror("failed to Bind");
//        exit(EXIT_FAILURE);
//    }
//    if (listen(sock_fd, maxPlayers) < 0) {
//        perror("failed to Listen");
//        exit(EXIT_FAILURE);
//    }
//    printf("Server started on port %d\n", port);
//
//
//     playerSockets = (int*)malloc(sizeof(int) * maxPlayers);
//     if(playerSockets == NULL){
//         perror("memory allocation faild!");
//         exit(EXIT_FAILURE);
//     }
//    memset(playerSockets, 0, sizeof(int) * maxPlayers);
//
//    fd_set read_fds,write_fds, master_fds;
//    FD_ZERO(&master_fds);
//    FD_ZERO(&write_fds);
//    FD_SET(sock_fd, &master_fds);
//    int max_fd = sock_fd;
//
//    while (1) {
//        read_fds = master_fds;
//        write_fds = master_fds;
//        printf("Server is ready to read from welcome socket %d\n", sock_fd);
//
//        if (select(max_fd + 1, &read_fds, &write_fds, NULL, NULL) < 0) {
//            perror("failed to select");
//            exit(EXIT_FAILURE);
//        }
//        if (FD_ISSET(sock_fd, &read_fds)) {
//            struct sockaddr_in client;
//            socklen_t client_len = sizeof(client);
//            int newPlayer_socket = accept(sock_fd, (struct sockaddr *) &client, &client_len);
//            if (newPlayer_socket < 0) {
//                perror("failed to Accept");
//                continue;
//            }
//
//
//            int players_id = -1;
//            for (int i = 0; i < maxPlayers; i++) {
//                if (playerSockets[i] == 0) {
//                    playerSockets[i] = newPlayer_socket;
//                    players_id = i + 1;
//                    break;
//                }
//
//            }
//            if(players_id == -1){
//                printf("Server full: rejecting new connection on socket %d\n", newPlayer_socket);
//                close(newPlayer_socket);
//                continue;
//            }
//
//            FD_SET(newPlayer_socket, &master_fds);
//            FD_SET(newPlayer_socket, &write_fds);
//            if(newPlayer_socket > max_fd){
//                max_fd = newPlayer_socket;
//            }
//
//            char welcome_message[256];
//            snprintf(welcome_message, sizeof(welcome_message),
//                     "Welcome to the game, your id is %d\n", players_id);
//            if (FD_ISSET(newPlayer_socket, &write_fds))
//                send(newPlayer_socket, welcome_message, strlen(welcome_message), 0);
//
//
//            char joined_message[256];
//            snprintf(joined_message, sizeof(joined_message),
//                     "Player %d joined the game\n", players_id);
//            for(int i=0; i< maxPlayers; i++){
//                if(playerSockets[i] != 0 && playerSockets[i] != newPlayer_socket){
//                    if (FD_ISSET(playerSockets[i], &write_fds))
//                    send(playerSockets[i], joined_message, strlen(joined_message), 0);
//                }
//            }
//
//            printf("Player %d connected on socket %d\n", players_id, newPlayer_socket);
//
//
//        }
//
//        for(int i = 0; i < maxPlayers; i++){
//            if(playerSockets[i] != 0 && FD_ISSET(playerSockets[i], &read_fds)){
//                printf("Server is ready to read from player %d on socket %d\n", i + 1, playerSockets[i]);
//
//
//                char buffer[256];
//                memset(buffer, 0, sizeof(buffer));
//
//                int bytes_to_read = recv(playerSockets[i], buffer, sizeof(buffer) - 1, 0);
//
//                if(bytes_to_read <=0){
//                    //printf("Player %d disconnected\n", i+1);
//                    char disconnect_msg[256];
//                    snprintf(disconnect_msg, sizeof(disconnect_msg), "Player %d disconnected\n", i+1);
//                    for (int j = 0; j < maxPlayers; j++) {
//                        if (playerSockets[j] != 0 && j != i) {
//                            if (FD_ISSET(playerSockets[j], &write_fds))
//                            send(playerSockets[j], disconnect_msg, strlen(disconnect_msg), 0);
//                        }
//                    }
//
//
//
//                    int tmp_socket = playerSockets[i];
//                    close(playerSockets[i]);
//                    FD_CLR(playerSockets[i], &master_fds);
//                    FD_CLR(playerSockets[i], &write_fds);
//                    //FD_CLR(playerSockets[i], &read_fds);
//                    playerSockets[i] = 0;
//
//                    if (tmp_socket == max_fd) {
//                        max_fd = sock_fd;
//                        for (int j = 0; j < maxPlayers; j++) {
//                            if (playerSockets[j] > max_fd) {
//                                max_fd = playerSockets[j];
//                            }
//                        }
//                    }
//
//
//
//
//
//                    continue;
//                }
//
//
//                int player_guess = atoi(buffer);
//                char guess_message[256];
//
//                snprintf(guess_message, sizeof(guess_message),
//                         "Player %d guessed %d\n", i+1, player_guess);
//                for(int j=0; j < maxPlayers; j++){
//                    if(playerSockets[j] != 0 ){
////                        if(FD_ISSET(playerSockets[j], &write_fds)) {
//                        printf("Server is ready to write to player %d on socket %d\n", j + 1, playerSockets[j]);
//                        if (FD_ISSET(playerSockets[j], &write_fds))
//                        send(playerSockets[j], guess_message, strlen(guess_message), 0);
//                        //}
//                    }
//                }
//
//                if(player_guess == numberToGuess){
//                    char winning_message[256];
//                    snprintf(winning_message, sizeof(winning_message),
//                             "Player %d wins\nThe correct number is %d\n", i+1 ,numberToGuess);
//
//                    for(int j=0; j < maxPlayers; j++){
//                        if(playerSockets[j] != 0){
//                            if (FD_ISSET(playerSockets[j], &write_fds))
//                            send(playerSockets[j], winning_message, strlen(winning_message), 0);
//
//                            close(playerSockets[j]);
//                            FD_CLR(playerSockets[j], &master_fds);
//                            FD_CLR(playerSockets[j], &write_fds);
//                            playerSockets[j] = 0;
//                        }
//
//                    }
//
//                    numberToGuess = (rand() % 100) + 1;
//                }else{
//                    char missed_message[256];
//                    snprintf(missed_message, sizeof(missed_message),
//                             "The guess %d is too %s\n", player_guess,
//                             (player_guess < numberToGuess) ? "low" : "high");
//                    if (FD_ISSET(playerSockets[i], &write_fds))
//                    send(playerSockets[i], missed_message, strlen(missed_message), 0);
//                }
//
//
//                }
//            }
//
//
//        }
//
//    free(playerSockets);
//    }
//    //test

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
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
        messagesQueue[playerIndex][0] = '\0';
    }

    if(strlen(messagesQueue[playerIndex]) + strlen(message) + 1 < BUFFER_SIZE){
        strcat(messagesQueue[playerIndex], message);
    }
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
    printf("Server started on port %d\n", port);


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
        write_fds = master_fds;

        printf("Server is ready to read from welcome socket %d\n", sock_fd);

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

            int players_id = -1;
            for (int i = 0; i < maxPlayers; i++) {
                if (playerSockets[i] == 0) {
                    playerSockets[i] = newPlayer_socket;
                    players_id = i + 1;
                    messagesQueue[i] = (char*)malloc(BUFFER_SIZE);
                    messagesQueue[i][0] = '\0';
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

            printf("Player %d connected on socket %d\n", players_id, newPlayer_socket);
        }

        for(int i = 0; i < maxPlayers; i++){
            if(playerSockets[i] != 0 ) {
                if (FD_ISSET(playerSockets[i], &write_fds) && messagesQueue[i][0] != '\0') {
                    send(playerSockets[i], messagesQueue[i], strlen(messagesQueue[i]), 0);
                    messagesQueue[i][0] = '\0';
                }

                if (FD_ISSET(playerSockets[i], &read_fds)) {


                    char buffer[256];
                    memset(buffer, 0, sizeof(buffer));

                    int bytes_to_read = recv(playerSockets[i], buffer, sizeof(buffer) - 1, 0);

                    if (bytes_to_read <= 0) {
                        //printf("Player %d disconnected\n", i+1);
                        char disconnect_msg[256];
                        snprintf(disconnect_msg, sizeof(disconnect_msg), "Player %d disconnected\n", i + 1);
                        for (int j = 0; j < maxPlayers; j++) {
                            if (playerSockets[j] != 0 && j != i && FD_ISSET(playerSockets[j], &write_fds)) {
                                send(playerSockets[j], disconnect_msg, strlen(disconnect_msg), 0);
                            }
                        }

                        int tmp_socket = playerSockets[i];
                        close(playerSockets[i]);
                        FD_CLR(playerSockets[i], &master_fds);
                        playerSockets[i] = 0;

                        if (tmp_socket == max_fd) {
                            max_fd = sock_fd;
                            for (int j = 0; j < maxPlayers; j++) {
                                if (playerSockets[j] > max_fd) {
                                    max_fd = playerSockets[j];
                                }
                            }
                        }
                        continue;
                    }


                    int player_guess = atoi(buffer);
                    char guess_message[256];

                    snprintf(guess_message, sizeof(guess_message),
                             "Player %d guessed %d\n", i + 1, player_guess);
                    for (int j = 0; j < maxPlayers; j++) {
                        if (playerSockets[j] != 0 && FD_ISSET(playerSockets[j], &write_fds)) {
                            printf("Server is ready to write to player %d on socket %d\n", j + 1, playerSockets[j]);
                            send(playerSockets[j], guess_message, strlen(guess_message), 0);

                        }
                    }

                    if (player_guess == numberToGuess) {
                        char winning_message[256];
                        snprintf(winning_message, sizeof(winning_message),
                                 "Player %d wins\nThe correct number is %d\n", i + 1, numberToGuess);

                        for (int j = 0; j < maxPlayers; j++) {
                            if (playerSockets[j] != 0 && FD_ISSET(playerSockets[j], &write_fds)) {
                                send(playerSockets[j], winning_message, strlen(winning_message), 0);
                            }
                            close(playerSockets[j]);
                            FD_CLR(playerSockets[j], &master_fds);
                            playerSockets[j] = 0;
                        }

                        numberToGuess = (rand() % 100) + 1;
                    } else {
                        char missed_message[256];
                        snprintf(missed_message, sizeof(missed_message),
                                 "The guess %d is too %s\n", player_guess,
                                 (player_guess < numberToGuess) ? "low" : "high");
                        if (FD_ISSET(playerSockets[i], &write_fds)) {
                            send(playerSockets[i], missed_message, strlen(missed_message), 0);
                        }
                    }
                }
            }
        }
    }
    free(playerSockets);
}
//test
