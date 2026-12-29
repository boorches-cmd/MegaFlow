#pragma once
#include <Arduino.h>
extern int nightMode;
// 9488 = ILI9488 SPI, 7796 = ST7796S SPI, 0 = только USB
#ifndef PANEL
#define PANEL 9488
#endif
#if PANEL
namespace lcd {
const byte CS=49, DC=48, RST=47;
void send(byte x){SPDR=x;while(!(SPSR&_BV(SPIF))){}}
void cmd(byte c){digitalWrite(DC,LOW);send(c);digitalWrite(DC,HIGH);}
void word16(uint16_t x){send(x>>8);send(x);}
void pixel(uint16_t c){
  if(nightMode)c=(c&0xf7de)>>1;
#if PANEL==9488
  send((c>>8)&248);send((c>>3)&252);send(c<<3);
#else
  word16(c);
#endif
}
void area(int x,int y,int w,int h){
  cmd(0x2A);word16(x);word16(x+w-1);
  cmd(0x2B);word16(y);word16(y+h-1);cmd(0x2C);
}
void init(){
  for(byte p=47;p<=49;p++)pinMode(p,OUTPUT);
  digitalWrite(CS,HIGH);
  pinMode(53,OUTPUT);pinMode(51,OUTPUT);pinMode(52,OUTPUT);
  SPCR=_BV(SPE)|_BV(MSTR);SPSR=_BV(SPI2X);
  digitalWrite(RST,LOW);delay(25);digitalWrite(RST,HIGH);delay(150);
  digitalWrite(CS,LOW);cmd(1);delay(150);cmd(0x11);delay(150);
  cmd(0x36);send(0x28);cmd(0x3A);send(PANEL==9488?0x66:0x55);
  cmd(0x29);delay(30);
  area(0,0,480,320);
  for(long i=0;i<153600L;i++)pixel(0);
  digitalWrite(CS,HIGH);
}
// 5 столбцов, младший бит сверху
const byte font[][5] PROGMEM={
{62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},
{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
{54,73,73,73,54},{6,73,73,41,30},
// А Б В Г Д Е Ж З
{126,9,9,9,126},{127,73,73,73,49},{127,73,73,73,54},{127,1,1,1,1},
{96,62,33,63,96},{127,73,73,73,65},{119,8,127,8,119},{34,65,73,73,54},
// И Й К Л М Н О П
{127,32,16,8,127},{126,33,18,9,126},{127,8,20,34,65},{64,62,1,1,127},
{127,2,12,2,127},{127,8,8,8,127},{62,65,65,65,62},{127,1,1,1,127},
// Р С Т У Ф Х Ц Ч
{127,9,9,9,6},{62,65,65,65,34},{1,1,127,1,1},{7,72,72,72,63},
{28,34,127,34,28},{99,20,8,20,99},{63,32,32,63,96},{7,8,8,8,127},
// Ш Щ Ъ Ы Ь Э Ю Я
{127,64,127,64,127},{63,32,63,32,127},{1,127,72,72,48},{127,72,48,0,127},
{127,72,72,72,48},{34,65,73,73,62},{127,8,62,65,62},{70,41,25,9,127},
{0,96,96,0,0},{8,8,8,8,8},{99,19,8,100,99},{32,16,8,4,2},
{6,9,9,6,0},{0,0,0,0,0},{125,84,84,84,69},{2,1,81,9,6}};
byte glyph(const char*& s){
  if(!*s)return 47;
  byte c=*s++;
  if(c==0xd0 && *s){
    byte d=*s++;
    if(d==0x81)return 48;
    if(d>=0x90 && d<=0xaf)return 10+d-0x90;
  }
  if(c==0xc2 && *s && byte(*s++)==0xb0)return 46;
  return c>='0'&&c<='9'?c-'0':c=='.'?42:c=='-'?43:c=='%'?44:c=='/'?45:c=='?'?49:47;
}
static byte old[8][24],desired[8][24];
static uint16_t desiredColor[8];
static byte rows=0,nextCell=0;
void forget(){memset(old,255,sizeof old);rows=0;nextCell=0;}
void update(byte row,const char* s,uint16_t color){
  if(!(rows&(1<<row))||desiredColor[row]!=color)memset(old[row],255,sizeof old[row]);
  desiredColor[row]=color;rows|=1<<row;
  for(byte i=0;i<24;i++)desired[row][i]=glyph(s);
}
void flush(){
  for(byte n=0;n<192;n++){
    byte row=nextCell/24,i=nextCell%24;
    if(++nextCell==192)nextCell=0;
    if(!(rows&(1<<row))||old[row][i]==desired[row][i])continue;
    byte k=desired[row][i];old[row][i]=k;
    digitalWrite(CS,LOW);area(24+i*18,9+row*40,18,21);
    for(byte y=0;y<21;y++)for(byte x=0;x<6;x++){
      uint16_t v=x<5 && (pgm_read_byte(&font[k][x])&(1<<(y/3)))?desiredColor[row]:0;
      pixel(v);pixel(v);pixel(v);
    }
    digitalWrite(CS,HIGH);return;
  }
}
}
#else
namespace lcd {void init(){} void update(byte,const char*,uint16_t){}}
#endif
