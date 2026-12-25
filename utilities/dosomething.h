#pragma once
#include<bits/stdc++.h>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include<cassert>
#include<cstdint>

using namespace std;
const size_t MAX_BUFFER_SIZE = 4096;

static int32_t readfull(int fd,char*buffer,size_t n){
    while(n>0){
        ssize_t rv = read(fd,buffer,n);
        
        if(rv<=0){
            return -1; // error or EOF
        }
        assert((size_t)(rv<=n));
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
        assert((size_t)(rv<=n));
        buffer+=rv; 
        n-= size_t(rv);

    }
    return 0;
}
