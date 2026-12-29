#pragma once
byte graphSpan=0,graphChannel=0;
int graphLow=0,graphHigh=1;
#if PANEL
namespace plot {
uint32_t revision=0;
byte span=255,channel=255,column=0;
bool shown=false;
void draw(){
  const byte count=history::points[graphSpan];
  if(!shown||span!=graphSpan||channel!=graphChannel||revision!=history::revision){
    shown=true;span=graphSpan;channel=graphChannel;revision=history::revision;column=0;
    graphLow=254;graphHigh=0;
    for(byte age=0;age<count;age++){
      byte v=history::get(span,age,channel);
      if(v!=history::missing){graphLow=min(graphLow,int(v));graphHigh=max(graphHigh,int(v));}
    }
    if(graphLow>graphHigh){graphLow=channel==2?0:20;graphHigh=graphLow+1;}
    if(graphHigh==graphLow)++graphHigh;
  }
  if(column>=count)return;
  int left=column*480/count,right=(column+1)*480/count;
  byte v=history::get(span,count-1-column,channel);
  byte previous=column?history::get(span,count-column,channel):history::missing;
  int y=v==history::missing?-1:130-(v-graphLow)*120/(graphHigh-graphLow);
  int from=previous==history::missing?y:130-(previous-graphLow)*120/(graphHigh-graphLow);
  digitalWrite(lcd::CS,LOW);lcd::area(left,86,right-left,144);
  for(int row=0;row<144;row++){
    uint16_t color=row==140?0x7bef:y>=0&&row>=min(y,from)&&row<=max(y,from)?0x07ff:0;
    for(int x=left;x<right;x++)lcd::pixel(color);
  }
  digitalWrite(lcd::CS,HIGH);++column;
}
}
#endif
