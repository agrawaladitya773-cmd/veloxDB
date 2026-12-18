#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include "utilities/die.h"
#include "utilities/dosomething.h"

 using namespace std;
 

int main() {
int fd = socket(AF_INET, SOCK_STREAM, 0);
int val = 1;
setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));
// The above code creates a TCP socket and sets the SO_REUSEADDR option to allow the socket to bind to an address that is in a TIME_WAIT state. This is useful for quickly restarting a server without waiting for the socket to be released by the operating system.
struct sockaddr_in addr = {};
addr.sin_family = AF_INET;
addr.sin_addr.s_addr = ntohl(0); // Bind to all available interfaces
addr.sin_port = ntohs(1234);
int rv = bind(fd, (struct sockaddr*)&addr, sizeof(addr));
if(rv){
    die("bind()");
}
 rv = listen(fd, 5);
 if(rv){
    die("listen()");
 } // Start listening for incoming connections with a backlog of 5
// The above code binds the socket to port 1234 on all available network interfaces and starts liistening for incoming connections.
while (true) {
    //accept incoming connections
    struct sockaddr_in client_addr = {};
    socklen_t socklen = sizeof(client_addr);
    int conn_fd = accept(fd,(struct sockaddr*)&client_addr, &socklen);
    if (conn_fd < 0) {
        continue; // If accept fails, continue to the next iteration of the loop
    }
    while(true){
        int32_t err = one_request(conn_fd);
        if(err){
            break; // If handling the request fails, break out of the inner loop
        }
    }
    close(conn_fd); // Close the connection after handling it
}
return 0;;
}
