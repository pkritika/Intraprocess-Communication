#include <netinet/in.h> // structure for storing address information 
#include <stdio.h> 
#include <string.h>
#include <stdlib.h> 
#include <sys/socket.h> // for socket APIs 
#include <sys/types.h> 
#include <unistd.h> // for close()
#include "list.h"

#define PORT 9001
#define ACK "ACK " // Added a space for readability
  
int main(int argc, char const* argv[]) { 
    int n, val, idx;
    int servSockD = socket(AF_INET, SOCK_STREAM, 0); 
    char buf[1024];
    char sbuf[1024];
    char* token;
    struct sockaddr_in servAddr; 
    list_t *mylist;

    // --- Add setsockopt to prevent "Address already in use" error ---
    int opt = 1;
    if (setsockopt(servSockD, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    servAddr.sin_family = AF_INET; 
    servAddr.sin_port = htons(PORT); // This was missing
    servAddr.sin_addr.s_addr = INADDR_ANY; 
  
    if (bind(servSockD, (struct sockaddr*)&servAddr, sizeof(servAddr)) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }
    
    listen(servSockD, 1); 
    printf("Server listening on port %d...\n", PORT);
  
    int clientSocket = accept(servSockD, NULL, NULL); 
    if (clientSocket < 0) {
        perror("accept");
        exit(EXIT_FAILURE);
    }
    printf("Client connected.\n");
    
    mylist = list_alloc();  // create the list

    while(1){
        // --- FIX: Clear buffers at the start of each loop ---
        memset(buf, '\0', sizeof(buf));
        memset(sbuf, '\0', sizeof(sbuf));

        // --- FIX: Handle recv disconnect/error properly ---
        n = recv(clientSocket, buf, sizeof(buf) - 1, 0); // Read N-1 to leave space for '\0'

        if (n <= 0) {
            if (n == 0) {
                printf("Client disconnected.\n");
            } else {
                perror("recv");
            }
            break; // Exit the while loop
        }
        
        // buf[n] = '\0'; // Not needed since we memset buf and read N-1

        token = strtok(buf, " ");
        
        if (token == NULL) { // Handle empty command
            continue;
        }

        if(strcmp(token, "exit") == 0) {
            printf("Exit command received. Shutting down.\n");
            break; // Exit the while loop
        }
        else if(strcmp(token, "get_length") == 0) {
            val = list_length(mylist);
            sprintf(sbuf, "Length = %d", val);
        } 
        else if(strcmp(token, "add_front") == 0) {
            token = strtok(NULL, " ");
            if (token) {
                val = atoi(token);
                list_add_to_front(mylist, val);
                sprintf(sbuf, "%s%d", ACK, val);
            } else {
                sprintf(sbuf, "Error: Missing value for add_front");
            }
        }
        else if(strcmp(token, "remove_position") == 0) {
            token = strtok(NULL, " ");
            if (token) {
                idx = atoi(token);
                val = list_remove_at_index(mylist, idx);
                sprintf(sbuf, "Removed Item = %d", val);
            } else {
                sprintf(sbuf, "Error: Missing index for remove_position");
            }
        }
        else if(strcmp(token, "print") == 0) {
            // Handle case where listToString might return NULL (e.g., if list is empty)
            char* list_str = listToString(mylist);
            if (list_str) {
                snprintf(sbuf, sizeof(sbuf), "%s", list_str);
                free(list_str); // Assuming listToString allocates memory
            } else {
                sprintf(sbuf, "(empty list)");
            }
        }
        else if(strcmp(token, "add_back") == 0) {
            token = strtok(NULL, " ");
            if (token) {
                val = atoi(token);
                list_add_to_back(mylist, val);
                sprintf(sbuf, "%s%d", ACK, val);
            } else {
                sprintf(sbuf, "Error: Missing value for add_back");
            }
        }
        else if(strcmp(token, "remove_back") == 0) {
            val = list_remove_from_back(mylist);
            sprintf(sbuf, "Removed Item = %d", val);
        }
        else if(strcmp(token, "remove_front") == 0) {
            val = list_remove_from_front(mylist);
            sprintf(sbuf, "Removed Item = %d", val);
        }
        else if(strcmp(token, "get") == 0) {
            token = strtok(NULL, " ");
            if (token) {
                // --- FIX: Was using 'val' as index variable ---
                idx = atoi(token);
                val = list_get_elem_at(mylist, idx);
                sprintf(sbuf, "VALUE = %d", val);
            } else {
                sprintf(sbuf, "Error: Missing index for get");
            }
        }
        else if(strcmp(token, "add_position") == 0) {
            token = strtok(NULL, " ");
            if (token) {
                idx = atoi(token);
                token = strtok(NULL, " ");
                if (token) {
                    val = atoi(token);
                    list_add_at_index(mylist, val, idx); // Assuming (list, val, idx)
                    sprintf(sbuf, "%s%d", ACK, val);
                } else {
                    sprintf(sbuf, "Error: Missing value for add_position");
                }
            } else {
                sprintf(sbuf, "Error: Missing index for add_position");
            }
        }
        else {
            sprintf(sbuf, "Error: Unknown command '%s'", token);
        }
            
        send(clientSocket, sbuf, strlen(sbuf), 0);
    }
    
    // --- Clean up after loop exits ---
    list_free(mylist);
    close(clientSocket);
    close(servSockD);
    printf("Server shut down.\n");
  
    return 0; 
}