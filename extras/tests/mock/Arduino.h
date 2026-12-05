#pragma once
#include <stdint.h>
#include <stddef.h>
#define OUTPUT 1
#define LOW 0
#define HIGH 1
#define MSBFIRST 1
extern uint8_t g_out; extern int g_pwm[64]; extern unsigned long g_ms; extern int g_writes;
inline void pinMode(uint8_t, uint8_t){}
inline void digitalWrite(uint8_t p, uint8_t v){ if(p<64) g_pwm[p]= v?255:0; }
inline void analogWrite(uint8_t p, int v){ g_pwm[p]=v; }
inline void shiftOut(uint8_t,uint8_t,uint8_t,uint8_t v){ if(v==0 && g_writes>1 && (g_pwm[3]>0||g_pwm[5]>0||g_pwm[6]>0||g_pwm[9]>0)) __builtin_printf("ORDER BUG: bits cleared while enable on\n"); g_out=v; g_writes++; }
inline unsigned long millis(){ return g_ms; }
inline void delay(unsigned long d){ g_ms+=d; }
