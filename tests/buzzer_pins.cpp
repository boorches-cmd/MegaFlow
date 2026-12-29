#include "Board.h"
int main(){
  setup();buzzer::buzzerType=1;buzzer::clear();buzzer::play(buzzer::Check,0);
  assert(pin[44]==HIGH&&tonePin<0);
  buzzer::service(140,false,false);assert(pin[44]==LOW);
  buzzer::buzzerType=2;buzzer::play(buzzer::Check,200);
  assert(tonePin==44);buzzer::service(340,false,false);assert(tonePin<0);
  buzzer::buzzerType=0;buzzer::play(buzzer::Check,400);
  assert(pin[44]==LOW&&tonePin<0);
  page=SOUND;cursor=0;edit=0;editing=true;
  changeEdit(1);saveEdit();assert(buzzer::buzzerType==1);
  config::service(0);config::service(30000);
  while(config::step)config::service(30000);
  setup();assert(buzzer::buzzerType==1&&pin[44]==HIGH);
  page=SOUND;cursor=0;edit=1;editing=true;
  changeEdit(1);saveEdit();assert(buzzer::buzzerType==2);
  config::service(30001);config::service(60001);
  while(config::step)config::service(60001);
  setup();assert(buzzer::buzzerType==2&&tonePin==44);
  for(byte p:outs)assert(pin[p]==LOW);
  puts("RU8.1 active and passive buzzer on D44 OK");
}
