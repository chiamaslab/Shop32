#pragma once
#include <cstdint>
#include <cstdio>
#include <deque>
#include <string>
#include <cassert>
struct SerialType {
 std::deque<char> q;
 void begin(int) {}
 template<class... Args> void printf(const char *s, Args... vals){std::printf(s,vals...);}
 void println(const char *s){puts(s);}
 bool available(){return !q.empty();}
 char read(){char c=q.front();q.pop_front();return c;}
} Serial;
unsigned long long clock_ms=0;
uint32_t millis(){return clock_ms;}
void delay(unsigned long v){clock_ms+=v;}
int pins[40]={};
enum {HIGH=1,LOW=0,OUTPUT=2,LEDC_USE_XTAL_CLK=3};
void pinMode(int,int){}
void digitalWrite(int i,int n){pins[i]=n;}
unsigned frequency=0,duty=0;
bool ledcSetClockSource(int){return true;}
bool ledcAttach(int i,unsigned f,int n){assert(i==15&&n==13);frequency=f;return true;}
bool ledcDetach(int){frequency=duty=0;return true;}
bool ledcWrite(int, unsigned n){duty=n==8191?8192:n;return true;}
unsigned ledcRead(int){return duty;}
unsigned ledcReadFreq(int){return duty?frequency:0;}
