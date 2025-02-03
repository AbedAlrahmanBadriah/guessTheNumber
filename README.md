Guess the Number Server
Author: Abdualrahman Badrieh
ID: 322947227

What does this program do?
This program implements a multiplayer number guessing game using a TCP server with select() for handling multiple concurrent players.
The server listens for incoming connections, assigns each player an ID, and processes their guesses. Players receive feedback on their guesses and are notified when a player wins. The game continues indefinitely, resetting the number once a player wins.

Functions and Their Purposes
1. handle_sigint(int signal)
Purpose: Handles CTRL+C to free all allocated resources and properly close sockets before exiting.
Parameters: int signal – The interrupt signal.
2. message_queue(int playerIndex, char *message)
Purpose: Adds messages to the player's queue for later transmission.
Parameters:
playerIndex: The index of the player in the playerSockets array.
message: The message to queue for sending.
3. main(int argc, char *argv[])
Purpose: Initializes the server, manages player connections, processes guesses, and maintains the game loop.
Parameters: Command-line arguments for port number, seed, and max number of players.

How to Run the Code
Compile the program using:
gcc -o server gameServer.c

Run the server with:
./server <port> <seed> <max-number-of-players>
<port>: Port number (between 1 and 65535).
<seed>: Seed for random number generation.
<max-number-of-players>: Maximum concurrent players (must be ≥2).

Example Execution:
./server 8080 12345 4
This starts the server on port 8080 with a seed of 12345 and allows up to 4 players.

How to Test the Server
You can test the server using telnet by opening multiple terminals and connecting as players:
telnet localhost 8080
Each connection represents a new player.

Dependencies
Standard C libraries (stdio.h, stdlib.h, string.h, sys/socket.h, arpa/inet.h, unistd.h, sys/select.h).
The program is standalone; no external dependencies are needed.

Notes
Ensure the server runs before clients connect.
The program correctly cleans up memory and sockets when players disconnect.
Uses select() to handle multiple clients without threading.
Handles edge cases like client disconnections and invalid input.
