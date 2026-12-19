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
 class ringbuffer{
    public:
    explicit ringbuffer(size_t capacity): cap_(capacity){
        buf_ = static_cast <uint8_t* >(malloc(cap_));
    }
    
    ~ringbuffer() {
        free(buf_);
    }

    ringbuffer(const ringbuffer&) = delete;
    ringbuffer& operator = (const ringbuffer&) = delete;
    size_t size() const {return count_;}
    size_t capacity() const {return cap_;}
    size_t freespace() const {return cap_ -count_;}
    bool is_empty() const {return count_ ==0;}
    bool is_full() const {return count_ == cap_;}

    //append bytes to the back. safely returns false
    //if the caller tries to add more bytes than the free sapce()

    bool push (const uint8_t* src ,size_t len){
        if(len == 0) return true;
        if(!buf_ || len > freespace()) return false;

        //chunk 1 from tail to physical end of array
        size_t first_chunk = min(len ,cap_ - tail_);
        memcpy(buf_ + tail_, src, first_chunk);

        //chunk 2 if it warpped around, copy the rest starting at 0
        size_t second_chunk = len - first_chunk;
        if(second_chunk>0){
        memcpy(buf_ , src+first_chunk,second_chunk);
        }
    
    tail_ = (tail_ + len)%cap_;
    count_ += len;
    return true;
    }
        //read len bytes from the front without removing them
        //used by server to inspect 4 byte length header before consuming it
        bool peek(uint8_t* dst ,size_t len) const {
            if(len ==0) return true;
            if(!buf_ || len> count_) return false;
            size_t first_chunk = min(len ,cap_-head_);
            memcpy(dst,buf_+head_, first_chunk);
            size_t second_chunk = len - first_chunk;
            if(second_chunk > 0) {
                memcpy(dst + first_chunk, buf_, second_chunk);
            }
            return true;
        }
        //drop len bytes from front in o(1) time zero copying
        bool consume( size_t len){
            if(len> count_) return false;
            head_ = (head_ + len)% cap_;
            count_ -= len;
            return true;
        }
        //convenience helper: copy bytes out and remove them from front
        bool pop( uint8_t* dst, size_t len) {
            if(!peek(dst, len)) return false;
            return consume(len);
        }
        private:
        uint8_t* buf_ = nullptr;
        size_t cap_ =0;
        size_t head_ =0; //index of oldest unread byte
        size_t tail_ =0; //index where next byte be written
        size_t count_ = 0; // current number of stored bytes
 };