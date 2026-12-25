#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include "utilities/die.h"
#include "utilities/query.h"

using namespace std;


int main() {
int  fd = socket(AF_INET, SOCK_STREAM, 0);
if (fd<0) {
    die("socket()");
}


struct sockaddr_in addr = {};
addr.sin_family = AF_INET;
addr.sin_addr.s_addr = ntohl(INADDR_LOOPBACK); // Replace with the server's IP address
addr.sin_port = ntohs(1234); // Replace with the server's port
 int rv = connect(fd, (struct sockaddr*)&addr, sizeof(addr));
if (rv < 0) {
    die("connect()");
}

int32_t err = query(fd,"hello1");
if(err){
    goto L_DONE;
    cerr<<"query() failed"<<endl;
}
err = query(fd,"hello2");
if(err){
    goto L_DONE;
    cerr<<"query() failed"<<endl;
}       
err = query(fd,"hello3");
if(err){    
    goto L_DONE;
    cerr<<"query() failed"<<endl;
} 
L_DONE;
close(fd);      
return 0;
}