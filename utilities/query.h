#pragma once
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include<cstdint>
#include "dosomething.h"

using namespace std;
static int32_t query(int fd,const char *text){
    uint32_t len = (uint32_t)strlen(text);
    if(len>MAX_BUFFER_SIZE){
        cerr<<"query too long: "<<len<<endl;
        return -1;
    }
    char wbuffer[4+MAX_BUFFER_SIZE];
    memcpy(wbuffer,&len,4); //assuming little-endian    
    memcpy(&wbuffer[4],text,len);
    if(int32_t err = writefull(fd,wbuffer,4+len)){
        cerr<<"write() error: "<<endl;
        return err;
    }
    //4 bytes header
 char rbuffer[4+MAX_BUFFER_SIZE+1];
    errno = 0;
    int32_t err = readfull(fd,rbuffer,4);
    if(err){
        if(errno==0){
            cerr<<"client closed connection"<<endl;
        }
        else{
            cerr<<"read() error: "<<endl;
        }
        return err;
    }   
     memcpy(&len,rbuffer,4); //assuming little-endian
    if(len>MAX_BUFFER_SIZE){
        cerr<<"request too long: "<<len<<endl;
        return -1;
    }
 
    //read the request body
    err = readfull(fd,rbuffer+4,len);
    if(err){
        cerr<<"read() error: "<<endl;
        return err;
    }
    //do something with the request
    rbuffer[4+len] = '\0'; 
    printf("server says: %s\n",&rbuffer[4]);
    return 0;
}