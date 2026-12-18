#pragma once
#include<bits/stdc++.h>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include<cstdint>

using namespace std;
const size_t MAX_BUFFER_SIZE = 4096;

static int32_t readfull(int fd,char*buffer,size_t n){
    while(n>0){
        ssize_t rv = read(fd,buffer,n);
        if(rv<=0){
            return -1; // error or EOF
        }
        assert(rv<=n);
        buffer+=rv; 
        n-= size_t(rv);

    }
    return 0;
}
static int32_t writefull(int fd,const char*buffer,size_t n){
    while(n>0){
        ssize_t rv = write(fd,buffer,n);
        if(rv<=0){
            return -1; // error
        }
        assert(rv<=n);
        buffer+=rv; 
        n-= size_t(rv);

    }
    return 0;
}
static int32_t one_request(int connfd){
    //4 bytes header
    char rbuffer[4+MAX_BUFFER_SIZE+1];
    errno = 0;
    int32_t err = readfull(connfd,rbuffer,4);
    if(err){
        if(errno==0){
            cerr<<"client closed connection"<<endl;
        }
        else{
            cerr<<"read() error: "<<endl;
        }
        return err;

    }
    uint32_t len = 0;
    memcpy(&len,rbuffer,4); //assuming little-endian
    if(len>MAX_BUFFER_SIZE){
        cerr<<"request too long: "<<len<<endl;
        return -1;
    }
 
    //read the request body
    err = readfull(connfd,rbuffer+4,len);
    if(err){
        cerr<<"read() error: "<<endl;
        return err;
    }
    //do something with the request
    rbuffer[4+len] = '\0'; 
    printf("client says: %s\n",&rbuffer[4]);
    //send a response
    const char reply[] = "world";
    char wbuffer[4+sizeof(reply)];
    len = (uint32_t)sizeof(reply);
    memcpy(wbuffer,&len,4);
    memcpy(&wbuffer[4],reply,sizeof(reply));
    return writefull(connfd,wbuffer,4+sizeof(reply));
}
