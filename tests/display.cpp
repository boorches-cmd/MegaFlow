#include "Board.h"
void frames(int n){
  while(n--){++clockMs;render(clockMs);}
}
int main(){
  setup();hasNote=false;
  enabled[0]=enabled[1]=true;kRead=true;
  air10=190;coolant4=225;cutoff=85;
  manualF=45;manualP=60;
  state=State::Simulating;fan=100;pump=100;stage=6;
  frames(1600);
  assert(dash::bgRow==320&&SPDR.windows>320);
  assert(dash::fits("ВЫХОД ВЫКЛ",0,116));
  animations=0;frames(500);assert(!dash::oldFan&&!dash::oldDrops&&!dash::oldN);
  page=GRAPHS;
  for(int i=0;i<120;i++)history::add({byte(20+i),byte(140-i),byte(i%7)});
  frames(1600);assert(plot::column==history::points[0]);
  graphSpan=1;graphChannel=1;frames(520);assert(plot::column==history::points[1]);
  nightMode=1;frames(400);
  for(byte p:menuPages){page=p;frames(320);}
  mode=DEMO;testK=85;trip(5);frames(900);
  assert(page==HOME&&alarm==5&&!fan&&!pump&&(SPDR.expected==SPDR.pixels||!SPDR.expected));
  printf("RU7.5 TFT %d geometry and SPI lengths OK\n",PANEL);
}
