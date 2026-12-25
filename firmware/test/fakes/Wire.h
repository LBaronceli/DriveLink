#pragma once
#include <stdint.h>
#include <cstdlib>
#include <cstdio>
#include <string>
using String=std::string;
inline String operator+(String s,int i){return s+std::to_string(i);}
static uint32_t nowMs=100;
inline uint32_t millis(){return nowMs;}
struct FakeWire {
 uint8_t reg[16]={};
 int pos=-1;
 bool present=true,blockTime=false;
 void beginTransmission(int){pos=-1;}
 void write(uint8_t v){
  if(pos<0)pos=v;
  else reg[pos++]=v;
 }
 void write(uint8_t *data,int n){if(!blockTime)while(n--)write(*data++);}
 int endTransmission(bool=true){return !present;}
 int requestFrom(int,int n){return n;}
 uint8_t read(){return reg[pos++];}
} Wire;
