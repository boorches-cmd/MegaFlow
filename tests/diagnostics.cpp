#include "Board.h"

void drain(){
  for(int i=0;i<200;i++){serviceRetainedAlarm(clockMs);diag::service(clockMs);}
  assert(!diag::size&&!diag::journal.step);
}
int main(){
  setup();drain();
  mode=DEMO;cutoff=80;testK=80;
  trip(5);drain();
  diag::Entry entry;
  assert(diag::entryAt(0,entry)&&entry.code==diag::Fault&&entry.detail==5);
  testK=45;setup();assert(alarm==5&&diag::fault.water==320&&diag::fault.limit==80&&testK==45&&!running());
  clockMs=40;controls(clockMs);
  pin[42]=0;clockMs=50;controls(clockMs);
  clockMs=80;controls(clockMs);
  assert(alarm==5&&buzzer::muted&&!buzzer::on);
  testK=79;protection(100);pin[31]=0;protection(101);protection(2100);
  assert(alarm==5);
  protection(2101);drain();assert(!alarm&&!running()&&!buzzer::muted);
  setup();assert(!alarm&&!running());drain();
  for(int i=0;i<diag::capacity+4;i++){diag::enqueue(diag::Mode);drain();}
  assert(diag::entryAt(diag::capacity-1,entry)&&entry.code==diag::Mode);
  assert(!diag::entryAt(diag::capacity,entry));
  diag::JournalPreview preview;
  preview.update(diag::capacity-1);
  assert(preview.pending&&preview.offset==4&&!preview.found);
  for(int i=0;i<diag::capacity/4;i++)preview.update(diag::capacity-1);
  assert(preview.found&&!preview.pending);
  assert(diag::entryAt(diag::capacity-1,entry)&&preview.entry.seq==entry.seq);
  diag::enqueue(diag::Cleared);drain();assert(!diag::entryAt(0,entry));
  setup();drain();assert(diag::entryAt(0,entry)&&entry.code==diag::Boot);
  assert(!diag::entryAt(1,entry));
  diag::enqueue(diag::Mode);drain();
  int latest=diag::journal.address(diag::journal.head);
  EEPROM.bytes[latest+5]^=1;
  diag::loadJournal();
  assert(diag::entryAt(0,entry)&&entry.code==diag::Boot);
  drain();
  diag::journal.start({0,0,1,2,200,180,diag::Start,0,MAN,0});
  for(byte i=0;i<10;i++)diag::journal.service();
  diag::loadJournal();
  assert(diag::entryAt(0,entry)&&entry.code==diag::Boot);
  mode=MAN;cutoff=80;coolant4=327;kRead=true;lastK=clockMs;
  trip(2);drain();
  cutoff=90;coolant4=180;setup();drain();
  assert(alarm==2&&diag::fault.water==327&&diag::fault.limit==80);
  char row[90]={};
  renderFault(row,sizeof row,2,"");
  assert(strstr(row,"81.75"));
  renderFault(row,sizeof row,3,"");
  assert(strstr(row,"80.00"));
  renderFault(row,sizeof row,4,"");
  assert(strstr(row,"1.75"));
  kRead=true;lastK=clockMs;
  renderFault(row,sizeof row,5,"");
  assert(strstr(row,"45.00"));
  assert(diag::entryAt(1,entry)&&entry.code==diag::Fault&&entry.water==327&&entry.stage==80);
  MockEEPROM retained=EEPROM;
  for(int n=1;n<=sizeof(diag::Alarm)+1;n++){
    EEPROM=retained;setup();
    diag::clearAlarm();
    for(int i=0;i<n;i++)serviceRetainedAlarm(clockMs);
    setup();
    if(n<=sizeof(diag::Alarm))assert(alarm==2&&diag::latchError);
    else assert(!alarm&&!diag::latchError);
    assert(!running());
  }
  EEPROM=retained;setup();
  diag::clearAlarm();diag::latch.service();
  setup();assert(alarm==2&&diag::latchError&&!running());
  pin[31]=HIGH;protection(3000);pin[31]=LOW;protection(3001);protection(5001);drain();
  setup();assert(!alarm&&!diag::latchError&&!running());
  // Legacy latch and history carry the reason and original threshold, if recorded.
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
  puts("RU7.2 diagnostics, journal and buzzer OK");
}
