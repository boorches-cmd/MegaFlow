#include "Board.h"

void drain(){while(serviceRetainedAlarm(clockMs)){}}
static_assert(diag::capacity==10);

int main(){
  setup();
  assert(diag::size==1&&diag::entryAt(0)->code==diag::Boot);
  mode=DEMO;cutoff=80;testK=80;
  trip(5);drain();
  assert(diag::entryAt(0)->code==diag::Fault&&diag::entryAt(0)->detail==5);
  unsigned writes=EEPROM.writes;
  for(int i=0;i<14;i++){diag::enqueue(diag::Mode,byte(i));diag::service(clockMs);}
  assert(diag::size==10&&!diag::entryAt(10));
  for(byte i=0;i<10;i++)assert(diag::entryAt(i)->detail==13-i);
  assert(EEPROM.writes==writes&&alarm==5&&diag::fault.water==320);
  diag::clearJournal();assert(!diag::entryAt(0)&&diag::fault.limit==80&&alarm==5);
  assert(EEPROM.writes==writes);

  setup();assert(alarm==5&&!diag::faultSnapshot&&diag::fault.water==INT16_MIN&&!running());
  assert(diag::size==1&&diag::entryAt(0)->code==diag::Boot&&diag::entryAt(0)->seq==1);
  clockMs=40;controls(clockMs);
  pin[42]=0;clockMs=50;controls(clockMs);clockMs=80;controls(clockMs);
  assert(alarm==5&&buzzer::muted&&!buzzer::on);
  protection(100);pin[31]=0;protection(101);protection(2100);
  assert(alarm==5);
  protection(2101);drain();
  assert(!alarm&&!running()&&!buzzer::muted&&diag::entryAt(0)->code==diag::Reset);

  mode=MAN;cutoff=80;coolant4=327;kRead=true;lastK=clockMs;
  trip(2);drain();
  cutoff=90;coolant4=180;
  assert(diag::fault.water==327&&diag::fault.limit==80);
  char row[90]={};
  renderFault(row,sizeof row,2,"");assert(strstr(row,"81.75"));
  renderFault(row,sizeof row,3,"");assert(strstr(row,"80.00"));
  renderFault(row,sizeof row,4,"");assert(strstr(row,"1.75"));
  renderFault(row,sizeof row,5,"");assert(strstr(row,"45.00"));
  assert(diag::entryAt(0)->code==diag::Fault&&diag::entryAt(0)->water==327&&diag::entryAt(0)->stage==80);

  MockEEPROM retained=EEPROM;
  for(int n=1;n<=sizeof(diag::Interlock)+1;n++){
    EEPROM=retained;setup();
    diag::clearAlarm();
    for(int i=0;i<n;i++)serviceRetainedAlarm(clockMs);
    setup();
    if(n<=sizeof(diag::Interlock))assert(alarm==2&&diag::latchError);
    else assert(!alarm&&!diag::latchError);
    assert(!running());
  }
  EEPROM=retained;setup();diag::clearAlarm();diag::latch.service();
  setup();assert(alarm==2&&diag::latchError&&!running());
  pin[31]=HIGH;protection(3000);pin[31]=LOW;protection(3001);protection(5001);drain();
  setup();assert(!alarm&&!diag::latchError&&!running());

  EEPROM=MockEEPROM{};
  diag::PreviousAlarm previous={storage::marker,8,200,335,2,82,0};
  previous.crc=storage::crc(previous);
  memcpy(EEPROM.bytes+storage::faultBase,&previous,sizeof previous);
  setup();assert(alarm==2&&diag::fault.water==335&&diag::fault.limit==82&&diag::size==1);
  diag::clearAlarm();drain();setup();
  assert(!alarm&&!diag::latchError&&diag::size==1);
  assert(!memcmp(EEPROM.bytes+storage::faultBase,&previous,sizeof previous));

  EEPROM=MockEEPROM{};
  diag::LegacyAlarm legacy={storage::marker,7,2,82,0};
  legacy.crc=storage::crc(legacy);
  memcpy(EEPROM.bytes+storage::alarmBase,&legacy,sizeof legacy);
  setup();assert(alarm==2&&diag::fault.limit==82&&diag::fault.water==INT16_MIN);
  legacy.code=6;legacy.crc=storage::crc(legacy);
  memcpy(EEPROM.bytes+storage::alarmBase,&legacy,sizeof legacy);
  setup();assert(!alarm&&diag::latchError&&!running());
  buzzer::clear();buzzer::play(buzzer::Start,UINT32_MAX-40);
  assert(buzzer::on);buzzer::service(49,false,false);assert(!buzzer::on);
  buzzer::service(139,false,false);assert(buzzer::on);
  buzzer::service(229,false,false);assert(buzzer::signal==buzzer::Silent);
  puts("RU8.6 journal, retained interlock, migration and buzzer OK");
}
