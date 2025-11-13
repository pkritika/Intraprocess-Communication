#include <netinet/in.h> //structure for storing address information 
#include <stdio.h> 
#include <stdlib.h> 
#include <string.h>
#include <sys/socket.h> //for socket APIs 
#include <sys/types.h> 
#include <unistd.h> // for close()
  
#define PORT 9001
#define MAX_COMMAND_LINE_LEN 1024

char* getCommandLine(char *command_line){

  do{ 

            // Read input from stdin and store it in command_line. If there's an
            // error, exit immediately. (If you want to learn more about this line,
            // you can Google "man fgets")
        
            if ((fgets(command_line, MAX_COMMAND_LINE_LEN, stdin) == NULL) && ferror(stdin)) {
                fprintf(stderr, "fgets error");
                exit(0);
            }
 
        }while(command_line[0] == 0x0A);  // while just ENTER pressed
        command_line[strlen(command_line) - 1] = '\0';
        return command_line;
}

int main(int argc, char const* argv[]) 
{ 
    int sockID = socket(AF_INET, SOCK_STREAM, 0); 
    char buf[MAX_COMMAND_LINE_LEN];
    char responeData[MAX_COMMAND_LINE_LEN];

    struct sockaddr_in servAddr; 
  
    servAddr.sin_family = AF_INET; 
    servAddr.sin_port 
        = htons(PORT); // use some unused port number 
    servAddr.sin_addr.s_addr = INADDR_ANY; 
  
    int connectStatus 
        = connect(sockID, (struct sockaddr*)&servAddr, 
                  sizeof(servAddr)); 
  
    if (connectStatus == -1) { 
        printf("Error connecting to server...\n"); 
    } 
    else { 
        printf("Connected to server.\n");
        while(1) {
            printf("Enter Command (or menu): ");
            
            // --- FIX: Clear buffers at the start of each loop ---
            memset(buf, '\0', MAX_COMMAND_LINE_LEN);
            memset(responeData, '\0', MAX_COMMAND_LINE_LEN);

            getCommandLine(buf);

            // --- FIX: Handle "menu" locally before sending ---
            if (strcmp(buf, "menu") == 0) {
                printf("COMMANDS:\n---------\n1. print\n2. get_length\n3. add_back <value>\n4. add_front <value>\n5. add_position <index> <value>\n6. remove_back\n7. remove_front\n8. remove_position <index>\n9. get <index>\n10. exit\n");
                continue; // Skip send/recv and ask for next command
            }

            send(sockID, buf, strlen(buf), 0);  // send command and args to server

            // --- FIX: Handle "exit" after sending so server also exits ---
            if (strcmp(buf, "exit") == 0) {
                printf("Exiting.\n");
                break; // Exit the while loop
            }
    
            int received_bytes = recv(sockID, responeData, sizeof(responeData) - 1, 0);
            
            // --- FIX: Handle server disconnection ---
            if (received_bytes <= 0) {
                if (received_bytes == 0) {
                    printf("\nServer disconnected.\n");
                } else {
                    perror("recv");
                }
                break; // Exit the while loop
            }
            
            responeData[received_bytes] = '\0';
    
            printf("\nSERVER RESPONSE: %s\n", responeData); 
        }
    } 
 
    close(sockID); // Clean up the socket
    return 0; 
}