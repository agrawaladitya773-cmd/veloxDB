#pragma once
#include<bits/stdc++.h>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include<cstdint>
#include <poll.h>
using namespace std;
class bytequeue{
    public:
     bytequeue() = default;

     ~bytequeue(){
        free(buf_);
     }
     //prevent accidental shallow copies that would double free buf_
     bytequeue(const bytequeue&) = delete;
     bytequeue& operator(const bytequeue&) = delete;
     //add bytes to back, growing capacity dynamically if needed
     bool push(const uint8_t*src,sizet len){
        if(len == 0) return true;
        if(size_+len >cap){
            size_t new_cap = (cap_ ==0) ? 64 : cap_;
            while (new_cap < size_ + len) {
                new_cap *=2;
            }
            uint8_t* new_buf = static_cast< uint8_t* >(realloc(buf_, new_cap))
            if(!new_buf) return false; //out of memory
            buf_ = new_buf;
            cap_ = new_cap;
        }
        memcpy(buf_ + size_, src, len);
        size_ += len;
        return true;
     }
     //remove bytes from front
     //why is it slow: removing from front of a flat array req shifting
     // every remaining byte to left using memmove() so index 0 stays the front
     //takes o(n)per removal but in redis every operation is atomic ,it wastes time
      bool pop(size_t len){
        if(len > size_) return false;
        size_t remaining = size_ - len;
        if(remaining > 0) {
            memmove(buf_, buf_ + len, remaining);
        }
        size_ = remaining;
        return true;
      }
      size_t size() const { return size_;}
      const uint8_t* data()const { return buf_;}

      private:
      uint8_t* buf_ = nullptr;
      size_t size_ = 0;
    size_t cap_ =  0;
};