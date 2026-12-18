#pragma once
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>

using namespace std;

 static void die(const char* msg) {
    perror(msg);
    exit(EXIT_FAILURE);
 }
    