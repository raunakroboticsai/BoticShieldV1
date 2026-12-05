#include "BoticShieldV1.h"
#include <cstdio>
uint8_t g_out=0xEE; int g_pwm[64]; unsigned long g_ms=0; int g_writes=0; int fails=0;
#define EQ(a,b) do{ if((long)(a)!=(long)(b)){printf("FAIL line %d: %s = %ld, expected %ld\n",__LINE__,#a,(long)(a),(long)(b));fails++;} }while(0)
#define PW(a,b,c,d) do{EQ(g_pwm[3],a);EQ(g_pwm[5],b);EQ(g_pwm[6],c);EQ(g_pwm[9],d);}while(0)
int main(){
  for(int i=0;i<64;i++) g_pwm[i]=-1;
  BoticShieldV1 r;
  EQ(g_writes,0);
  r.begin(180);
  EQ(g_out,0x00); PW(0,0,0,0);                 // released = enables OFF
  r.forward(); EQ(g_out,0x66); PW(180,180,180,180);
  r.backward(); EQ(g_out,0x99);
  r.left(); EQ(g_out,0x44); PW(0,180,0,180);    // left side free
  r.right(); EQ(g_out,0x22); PW(180,0,180,0);
  r.sharpLeft(); EQ(g_out,0x55); PW(180,180,180,180);
  r.sharpRight(); EQ(g_out,0xAA);
  r.brake(); EQ(g_out,0xFF); PW(255,255,255,255);  // brake = enable full
  r.stop(); EQ(g_out,0x00); PW(0,0,0,0);
  // individual motors: schematic Q bits
  BoticMotor *m1=r.getMotor(1),*m2=r.getMotor(2),*m3=r.getMotor(3),*m4=r.getMotor(4);
  EQ(r.getMotor(0)==NULL,1); EQ(r.getMotor(5)==NULL,1);
  m1->run(FORWARD);  EQ(g_out,0x02); PW(180,0,0,0);   // Q1
  m1->run(BACKWARD); EQ(g_out,0x01);                  // Q0
  m1->run(RELEASE);
  m2->run(FORWARD);  EQ(g_out,0x04); PW(0,180,0,0);   // Q2, D5
  m3->run(FORWARD);  EQ(g_out,0x24); PW(0,180,180,0); // Q5, D6
  m4->run(FORWARD);  EQ(g_out,0x64); PW(0,180,180,180); // Q6, D9
  // independent speeds
  m1->run(FORWARD); m1->setSpeed(100); m2->setSpeed(50); m3->setSpeed(255); m4->setSpeed(10);
  PW(100,50,255,10); EQ(r.getMotorSpeed(2),50);
  r.setSpeed(200); PW(200,200,200,200); EQ(r.getSpeed(),200);
  r.setSideSpeed(120,220); PW(120,220,120,220);
  // speed change while released doesn't turn motor on
  r.stop(); r.setSpeed(150); PW(0,0,0,0);
  // trim
  r.setMotorTrim(2,90); r.forward(); PW(150,135,150,150);
  r.setMotorTrim(2,100);
  // tankDrive / arcade
  r.tankDrive(200,-100); EQ(g_out, 0x02|0x20|0x08|0x80); PW(200,100,200,100);
  r.tankDrive(0,255); EQ(g_out,0x44); PW(0,255,0,255);
  r.tankDrive(-999,999); PW(255,255,255,255); EQ(g_out,0x55);
  r.arcadeDrive(200,100); PW(255,100,255,100); EQ(g_out,0x66);
  r.arcadeDrive(0,-150); EQ(g_out,0x55); PW(150,150,150,150);
  // velocity
  r.stop(); m3->setVelocity(-80); EQ(g_out,0x10); EQ(g_pwm[6],80);
  // inversion
  r.setSpeed(150); r.stop(); r.setMotorInverted(3,true); r.forward();
  EQ(g_out,0x56);   // M3 uses Q4 instead of Q5
  m3->setInverted(false); EQ(g_out,0x66);
  // runAll
  r.runAll(FORWARD,BACKWARD,RELEASE,BRAKE); EQ(g_out,0x02|0x08|0xC0); PW(150,150,0,255);
  // sendRaw sync + enables
  r.sendRaw(0x99); EQ(m1->getCommand(),BACKWARD); EQ(m4->getCommand(),BACKWARD); PW(150,150,150,150);
  r.sendRaw(0x00); PW(0,0,0,0);
  // moveFor / timers
  g_ms=1000; r.moveFor('F',500); EQ(g_ms,1500); EQ(g_out,0x00);
  r.startMove('S',300); EQ(g_out,0x55); EQ(r.isMoving(),1);
  g_ms+=299; EQ(r.update(),1); g_ms+=1; EQ(r.update(),0); EQ(g_out,0x00);
  r.startMove('F',100); r.left(); g_ms+=500; r.update(); EQ(g_out,0x44);
  r.startMove('F',100); r.tankDrive(50,50); EQ(r.isMoving(),0);
  g_ms=(unsigned long)0-0x100; r.startMove('B',0x200); g_ms=0x50; EQ(r.update(),1); g_ms=0x100; EQ(r.update(),0);
  // configureMotor to new pin
  r.stop(); r.configureMotor(1,1,0,11); r.getMotor(1)->setSpeed(77); r.getMotor(1)->run(FORWARD); EQ(g_pwm[11],77); EQ(g_out,0x02);
  // custom pins
  BoticShieldV1 c(7,8,4,44,45,46,2); c.begin(90); c.forward(); EQ(g_pwm[44],90); EQ(g_pwm[2],90);
  // refresh rewrites enables even if cache says same
  { BoticShieldV1 q; q.begin(120); q.forward(); g_pwm[9]=0; q.refresh(); EQ(g_pwm[9],120); EQ(g_out,0x66); }
  printf(fails? "%d FAILURES\n":"ALL TESTS PASSED\n",fails); return fails!=0;
}
