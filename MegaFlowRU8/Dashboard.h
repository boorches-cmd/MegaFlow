#pragma once
#if PANEL
#include "Graphics.h"
namespace dash {
using namespace lcd;
const uint16_t NAV=0x1168,BG=0xefbf,ICE=0xdf9f,WH=0xffff,BLUE=0x035a,RED=0xd104,TEAL=0x044d,GOLD=0xfecd;
byte lastScreen=255,task=0,repeat=0;
uint16_t bgRow=0,pos=0,paint=0;
constexpr byte labelCount=18;
char saved[labelCount][24];
uint16_t fgOld[labelCount],bgOld[labelCount];
void window(int x,int y,int w,int h){digitalWrite(CS,LOW);area(x,y,w,h);}
void finish(){digitalWrite(CS,HIGH);}
void background(bool main){
  window(0,bgRow,480,1);
  for(int x=0;x<480;x++){
    if(main){
      if(!repeat){
        byte key=pgm_read_byte(scene+pos++);
        repeat=key&128?pgm_read_byte(scene+pos++):1;
        paint=pgm_read_word(bgColors+(key&127));
      }
      --repeat;
    }
    pixel(main?paint:0);
  }
  finish();++bgRow;
}
uint16_t mix(uint16_t a,uint16_t b){
  return (a&b)+(((a^b)&0xf7de)>>1);
}
byte getChar(const char*& p,byte f){
  byte g;
  if(*p=='+'){g=49;++p;}else g=glyph(p);
  if(!f)return g;
  if(g>=10)g=g==27?10:g==42?11:g==43?12:g==44?13:g==46?14:g==49?16:15;
  return 50+(f-1)*17+g;
}
bool fits(const char* text,byte font,int width){
  int total=0;
  byte gap=font==3?2:1;
  while(*text){
    byte g=getChar(text,font);
    total+=pgm_read_word(metrics+2*g+1);
    if(total>width)return false;
    total+=gap;
  }
  return true;
}
bool paintedField=false;
void field(byte id,int x,int y,int w,byte h,const char* s,byte f,uint16_t fg,uint16_t bg){
  if(!strcmp(saved[id],s)&&fgOld[id]==fg&&bgOld[id]==bg)return;
  paintedField=true;
  if(strlen(s)<sizeof saved[id])strcpy(saved[id],s);
  else saved[id][0]=0;
  fgOld[id]=fg;bgOld[id]=bg;
  while(f&&!fits(s,f,w))--f;
  byte widths[28],count=0;uint16_t addr[28];int len=0;
  const char* p=s;
  byte gap=f==3?2:1,ht=f==0?14:f==1?18:f==2?21:24;
  while(*p&&count<28){
    byte g=getChar(p,f);
    byte wi=pgm_read_word(metrics+2*g+1);
    if(len+wi>w)break;
    widths[count]=wi;addr[count++]=g==47||g==65||g==82||g==99?65535:pgm_read_word(metrics+2*g);
    len+=wi+gap;
  }
  if(count)len-=gap;
  uint16_t half=mix(bg,fg),colors[]={bg,mix(bg,half),mix(fg,half),fg};
  window(x,y,w,h);
  for(byte line=0;line<h;line++){
    int ry=line-(h-ht)/2,offset=0;
    if(ry>=0&&ry<ht){
      offset=(w-len)/2;for(int z=0;z<offset;z++)pixel(bg);
      for(byte i=0;i<count;i++){
        if(i)for(byte j=0;j<gap;j++){pixel(bg);offset++;}
        uint16_t bit=ry*widths[i];
        for(byte k=0;k<widths[i];k++,bit++){
          byte a=addr[i]==65535?0:pgm_read_byte(shape+addr[i]+(bit>>2));
          pixel(colors[(a>>(6-2*(bit&3)))&3]);
        }
        offset+=widths[i];
      }
    }
    while(offset++<w)pixel(bg);
  }
  finish();
}
void blade(byte phase){
  window(17,50,44,44);
  const byte* a=rotors+phase*968;
  for(int i=0;i<968;i++){
    byte v=pgm_read_byte(a+i);pixel(pgm_read_word(rotColors+(v>>4)));pixel(pgm_read_word(rotColors+(v&15)));
  }
  finish();
}
void flame(byte n,byte phase){
  // Один проход по окну, шесть независимых фаз.
  window(77,198,62,40);
  for(byte y=0;y<40;y++){
    int out=0;
    for(byte i=0;i<n;i++){
      byte width=n<=4?14:n==5?12:10;
      int x=(62-n*width)/2+i*width;
      while(out<x){pixel(0x3125);out++;}
      byte frame=(phase+3*i)&7;
      const byte* a=flames+280*frame+7*y;
      byte u=0;
      for(byte j=0;j<width;j++){
        byte xx=width==10?j+(j>=3)+(j>=7)+1:width==12?j+1:j;
        u=pgm_read_byte(a+xx/2);
        pixel(pgm_read_word(fireColors+((xx&1)?(u&15):(u>>4))));out++;
      }
    }
    while(out++<62)pixel(0x3125);
  }
  finish();
}
void drops(byte offset,byte amount){
  window(140,203,13,35);
  for(int y=0;y<35;y++)for(int x=-6;x<=6;x++){
    uint16_t c=0x3125;
    for(byte i=0;i<amount;i++){
      int z=(int(offset)+i*(amount==3?15:22))%45-6;
      int v=y-z;
      if(v>=-6&&v<=4&&((v<0&&abs(x)*3<=2*(6+v))||(v>=0&&x*x+v*v<=16)))
        c=x==-2&&v>=0&&v<3?0xfffb:x<1?0xff04:0xfc60;
    }
    pixel(c);
  }
  finish();
}
void valve(){
  window(207,210,25,20);
  for(int y=0;y<20;y++)for(int x=-12;x<=12;x++){
    int r=y<10?10-y:y-9;
    uint16_t c=abs(x)<=4?(abs(x)==4?NAV:0xfcc0):BG;
    if(abs(x)<=r+1)c=r>=9||abs(x)>=r||r==1?NAV:0x7bef;
    pixel(c);
  }
  finish();
}
byte rankNow(){
  if(!running()||alarm||waiting()||!pump)return 0;
  if(mode==MAN)return byte(1+(pump-1)*6/100);
  return stage;
}
void temperature(char* s,int v,int mul){
  if(v==INT16_MIN)copyText(s,UI("--"));
  else format(s,24,UI(FLASH_STRING "%d.%d°С"),v<0?UI("-"):UI("+"),abs(v)/mul,(abs(v)%mul)*10/mul);
}
void labels(byte id,uint32_t t){
  char s[32]={};
  bool demo=mode==DEMO,calc=mode!=MAN;
  int aa=demo?testA*10:enabled[0]&&validA(t)?airValue():INT16_MIN;
  int kk=demo?testK*4:enabled[1]&&validK(t)?waterValue():INT16_MIN;
  byte rn=mode==MAN?rankNow():stage;
  switch(id){
    case 0:copyText(s,UI("РУ8.6"));field(id,201,7,67,19,s,0,0x87ff,0x224c);break;
    case 1:format(s,sizeof s,UI("СТУП. %d / 6"),rn);field(id,272,6,76,21,s,0,WH,NAV);break;
    case 2:copyText(s,demo?UI("МОДЕЛЬ"):calc?UI("АВТО"):UI("РУЧНОЙ"));field(id,354,6,114,21,s,0,WH,0x034c);break;
    case 3:temperature(s,kk,4);field(id,221,68,124,39,s,kk>=400?2:3,RED,ICE);break;
    case 4:format(s,sizeof s,UI("%d°С"),waterTarget);field(id,262,123,82,20,s,1,NAV,GOLD);break;
    case 5:temperature(s,aa,10);field(id,358,64,110,27,s,2,BLUE,WH);break;
    case 6:format(s,sizeof s,UI("%d°С"),airTarget);field(id,401,94,66,17,s,0,NAV,WH);break;
    case 7:if(enabled[0]&&validA(t)&&humidity>=0)format(s,sizeof s,UI("%d%%"),humidity);
      else copyText(s,UI("--"));field(id,389,118,71,24,s,1,NAV,WH);break;
    case 8:copyText(s,alarm?UI("АВАРИЯ"):waiting()?UI("ЖДУ ИК"):state==State::SelfTest?UI("ПРОВЕРКА"):!running()?UI("ОЖИДАНИЕ"):demo?UI("МОДЕЛЬ"):UI("ВЫХОДЫ ШИМ"));field(id,218,150,130,24,s,0,WH,alarm?0xb800:TEAL);break;
    case 9:copyText(s,UI("Д39 ОТКР."));field(id,355,150,116,24,s,0,WH,NAV);break;
    case 10:format(s,sizeof s,UI("%d%%"),shownFan());field(id,0,125,51,23,s,1,BLUE,BG);break;
    case 11:format(s,sizeof s,UI("%d%%"),shownPump());field(id,253,194,104,31,s,3,0xba40,BG);break;
    case 12:format(s,sizeof s,UI("%d%%"),mode==MAN?manualFanGoal():goalF);field(id,0,164,50,16,s,0,NAV,BG);break;
    case 13:format(s,sizeof s,UI("ЗАД. %d%%"),mode==MAN?manualPumpGoal():goalP);field(id,292,269,87,18,s,0,NAV,BG);break;
    case 14:copyText(s,alarm?UI("АВАРИЯ"):waiting()?UI("ЖДУ ИК"):diag::waterBad?UI("ОШ. К"):diag::airBad?UI("ОШ. А"):running()&&calc&&limited?UI("ПРЕДЕЛ"):mode==MAN?UI("ИК ВНЕ РЕЖ."):!irControl?UI("БЕЗ ИК"):proved?UI("ИК ДА"):UI("ИК НЕТ"));field(id,78,293,93,22,s,0,alarm?0xfb28:mode!=MAN&&proved?0x67d5:GOLD,NAV);break;
    case 15:copyText(s,aa==INT16_MIN?UI("--"):aa<airTarget*10?UI("ДА"):UI("НЕТ"));field(id,244,293,75,22,s,0,GOLD,NAV);break;
    case 16:if(cutoff)format(s,sizeof s,UI("%d°С"),cutoff);else copyText(s,UI("--"));field(id,399,293,77,22,s,1,WH,NAV);break;
    case 17:
      if(config::blocked())copyText(s,UI("БЛОК"));
      else if(config::failed)copyText(s,UI("ОШИБ"));
      else if(config::dirty||config::step)copyText(s,UI("ЗАП"));
      else if(running())format(s,sizeof s,UI("%lu " FLASH_STRING),(unsigned long)(stats::session<60?stats::session:stats::session<3600?stats::session/60:min(stats::session/3600,uint32_t(999))),stats::session<60?UI("С"):stats::session<3600?UI("М"):UI("Ч"));
      else copyText(s,UI("--"));field(id,0,210,50,18,s,0,NAV,BG);break;
  }
}
uint32_t fanTime,dropTime,fireTime,labelTime;
byte rotor=0,drip=0,flick=0,prevValve=2,oldN=255,oldDrops=255,oldFan=255;
bool active(uint32_t t){
  bool main=page==HOME&&!alarm&&!diag::latchError&&!modeDialog&&!hasNote;
  static int previousNight=-1;
  if(lastScreen!=byte(main)||previousNight!=nightMode){
    previousNight=nightMode;
    lastScreen=main;bgRow=pos=repeat=task=0;
    memset(saved,0,sizeof saved);prevValve=2;oldN=oldDrops=oldFan=255;
    lcd::forget();
  }
  if(bgRow<320){
    if(!main){
      window(0,bgRow,480,2);for(int i=0;i<960;i++)pixel(0);finish();bgRow+=2;
    }else background(true);
    return true;
  }
  if(!main)return false;
  byte n=animations&&(mode==DEMO||(mode==AUTO_VIEW&&irControl&&proved))?rankNow():0;
  byte amount=animations&&pump?1+(pump-1)/34:0;
  if(prevValve!=0){valve();labels(9,t);prevValve=0;return true;}
  static byte next=0;
  for(byte i=0;i<4;i++){
    byte job=next;next=(next+1)&3;
    if(job==0&&(oldN!=n||(n&&t-fireTime>=95UL))){
    fireTime=t;oldN=n;flick=(flick+1)&7;flame(n,flick);return true;
  }
  if(job==1&&(oldFan!=(animations?fan:0)||(animations&&fan&&t-fanTime>=uint32_t(3000/(5+fan))))){
    oldFan=animations?fan:0;fanTime=t;rotor=animations&&fan?(rotor+1)%10:0;blade(rotor);return true;
  }
  if(job==2&&(oldDrops!=amount||(amount&&t-dropTime>=uint32_t(1200/(17+pump))))){
    oldDrops=amount;dropTime=t;drip=(drip+1+pump/40)%45;drops(drip,amount);return true;
  }
    if(job==3&&t-labelTime>=3){
      labelTime=t;paintedField=false;
      for(byte j=0;j<4;j++){
        labels(task,t);task=(task+1)%labelCount;
        if(paintedField)return true;
      }
    }
  }
  return true;
}
}
#endif
