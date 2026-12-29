#include "Board.h"
int main(){
  setup();buzzer::buzzerType=1;buzzer::clear();buzzer::play(buzzer::Check,0);
  assert(pin[44]==HIGH&&tonePin<0);
  buzzer::service(140,false,false);assert(pin[44]==LOW);
  buzzer::buzzerType=2;buzzer::play(buzzer::Check,200);
  assert(tonePin==44);buzzer::service(340,false,false);assert(tonePin<0);
  buzzer::buzzerType=0;buzzer::play(buzzer::Check,400);
  assert(pin[44]==LOW&&tonePin<0);
  for(byte p:outs)assert(pin[p]==LOW);
  puts("RU7.5 active and passive buzzer on proposed pin OK");
}
