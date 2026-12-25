#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <cerrno>
#include <cstdint>
#include <vector>
#include <unordered_map>
#include <memory>
#include <string>
#include <algorithm>
#include<csignal>
#include "utilities/die.h"
#include "utilities/ringbuffer.h"

 using namespace std;
 const size_t MAX_MSG_SIZE = 4096;
 const size_t BUF_CAPACITY = 16384; 
 //every client gets its own buffer and flags - pre connection state
 struct conn{
    int fd = -1;
    ringbuffer incoming;
    ringbuffer outgoing;
    bool want_close = false;

    explicit conn(int client_fd)
    : fd(client_fd),incoming(BUF_CAPACITY),outgoing(BUF_CAPACITY) {}
 };
 //make socket non blocking so accept(), read(), write() never freeze
 static void fdset(int fd){
    errno = 0;
    int flags = fcntl(fd, F_GETFL, 0);
    if(flags < 0){
        die("fcntl(F_GETFL)");
    }
    flags |= O_NONBLOCK;
    if(fcntl(fd,F_SETFL, flags)< 0){
        die("fcntl(F_SETFL)");
    }
 }
 //checks if one complete message (4 byte length + payload) is ready for incoming
 //if yes, moves it into outgoing to echo back and returns true
 //if incomplete leaves the byte alone and return false
 static bool new_req(conn*conn){
    if(conn->incoming.size()<4){
        return false;
    }
    uint8_t hdr[4];
    conn->incoming.peek(hdr, 4); // peek without removing.

    uint32_t len = 0;
    memcpy(&len, hdr, 4);//little endian

    if(len > MAX_MSG_SIZE){
        cerr << "request too long:" << len << endl;
        conn->want_close =  true;
        return false;
    }
    //wait if the full payload hasn't arrived yet (handels partial reads)
    size_t totalsize = 4 + (size_t)len;
    if(conn->incoming.size()<totalsize){
        return false;
    }
    //wait if outgoing buffer doesn't have room yet
    if (conn->outgoing.freespace() <  totalsize) {
        return false;
    }
    //full message is ready pop it from incoming and push to outgoing (echo)
    vector<uint8_t> frame(totalsize);
    conn->incoming.pop(frame.data(), totalsize);

    string msg(reinterpret_cast<char*>(frame.data()+4), len);
    cout << "fd = " << conn->fd << " client says:" << msg << endl;
    conn->outgoing.push(frame.data(), totalsize);
    return true;
 }
 // does one non - blocking read() into incoming, then prases all complete message.
static void handle_read (conn*conn){
size_t space = conn->incoming.freespace();
if (space == 0) return;

uint8_t buf[4096];
size_t to_read = min(space, sizeof(buf));
ssize_t rv = read(conn->fd, buf, to_read);
if(rv < 0) {
    if(errno==EAGAIN || errno == EWOULDBLOCK || errno == EINTR) 
    { 
    return; //not ready now
}
cerr << "read() error on fd = "<< conn->fd <<endl;
conn->want_close = true;
return;
}
if(rv == 0){
    //client closed the connection cleanly
    conn->want_close = true;
    return;
}
conn->incoming.push(buf,(size_t)rv);
//loop in case of multiple message arrive together in one read()
while (new_req(conn)){}
}
//does one non blocking write() from outgoing, removing only bytes actually sent.
static void handle_write(conn*conn){
    if(conn->outgoing.is_empty()) return;
    uint8_t buf[4096];
    size_t to_write = min(conn->outgoing.size(),sizeof(buf));
    conn->outgoing.peek(buf, to_write);
    ssize_t rv = write(conn->fd, buf, to_write);
    if(rv< 0){
          if(errno==EAGAIN || errno == EWOULDBLOCK || errno == EINTR) 
    { 
    return; //kernel buffer temprarily full, wait for next pollout
}
cerr << "write() error on fd" << conn->fd << endl;
conn->want_close = true;
return;
}
//consume only the rv bytes that actually went out(handels partial writes)
conn->outgoing.consume((size_t)rv);
//if incoming was paused waiting for outgoing space, process it now
while(!conn->want_close && new_req(conn)) {}
}


int main() {
    signal(SIGPIPE, SIG_IGN);
int fd = socket(AF_INET, SOCK_STREAM, 0);
if(fd<0){
    die("socket()");
}
int val = 1;
setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));
// The above code creates a TCP socket and sets the SO_REUSEADDR option to allow the socket to bind to an address that is in a TIME_WAIT state. This is useful for quickly restarting a server without waiting for the socket to be released by the operating system.
struct sockaddr_in addr = {};
addr.sin_family = AF_INET;
addr.sin_addr.s_addr = htonl(0); // Bind to all available interfaces
addr.sin_port = htons(1234);
if(bind(fd, (struct sockaddr*)&addr, sizeof(addr))<0){
    die("bind()");
}
    if(listen(fd,SOMAXCONN)< 0){
        die("listen()");
    }

//make the listeing socket non blocking
fdset(fd);
cout<<"server listening on port 1234"<<endl;

unordered_map<int,unique_ptr<conn>> conns;
vector<struct pollfd> poll_args;
// the event loop
while (true) {
    poll_args.clear();
    //always watch the listenign socket for new clients
    struct pollfd listen_pfd = {fd, POLLIN, 0};
    poll_args.push_back(listen_pfd);
    //1 to n watch every active client
    for(const auto& kv : conns) {
        conn*conn = kv.second.get();
        struct pollfd pfd = {conn->fd, 0 ,0};
        if( conn->incoming.freespace()>0){
            pfd.events |= POLLIN;

        }
        //only ask for pollout when we actually have reply to send
        if(!conn->outgoing.is_empty()){
            pfd.events |= POLLOUT;
        }
        poll_args.push_back(pfd);
        
    }
    //the only place server is allowed to sleep
    int rv = poll(poll_args.data(), (nfds_t)poll_args.size(),-1);
    if(rv<0){
        if(errno == EINTR) continue;
        die("poll()");
    }
    //accept any new client waiting on listening socket
    if (poll_args[0].revents & POLLIN) {
    
        while (true) {
    struct sockaddr_in client_addr = {};
    socklen_t socklen = sizeof(client_addr);
    int conn_fd = accept(fd,(struct sockaddr*)&client_addr, &socklen);
    if (conn_fd < 0) {
         if (errno == EAGAIN || errno  == EWOULDBLOCK) {
            break;//no more pending clients right now
         }
         break;
    }
   fdset(conn_fd);//every client socket must be non blocking too
   conns[conn_fd] = make_unique<conn>(conn_fd);
   cout<<"client connected"<<conn_fd<<endl;
}
    }
    //service every client socket that poll woke us for
for(size_t i =1 ;i< poll_args.size();++i){
    int client_fd = poll_args[i].fd;
    short revents = poll_args[i].revents;
    if (revents == 0) continue;
    
    auto it = conns.find(client_fd);
    if (it == conns.end()) continue;
    conn*conn = it->second.get();
    if(revents & POLLIN) {
        handle_read(conn);
    }
    if(revents & POLLOUT && !conn->want_close){
        handle_write(conn);
    }
        //cleanup if error, hangup, or want_Close was set
        if((revents & (POLLERR | POLLNVAL))
        ||((revents & POLLHUP) && !(revents & POLLIN))
        || conn->want_close) {
            cout<< "client disconnected" << client_fd << endl;
            close(client_fd);
            conns.erase(it);//unique pointer automatically frees both the ring buffers
        }
    }

}
    close(fd); // Close the connection after handling it

return 0;
}


