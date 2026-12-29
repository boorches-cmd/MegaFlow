#include "Board.h"

static_assert(diag::capacity==10);

int main(){
  setup();
  assert(diag::size==1&&diag::entryAt(0)->code==diag::Boot);
  mode=DEMO;cutoff=80;testK=80;
  trip(5);
  assert(diag::entryAt(0)->code==diag::Fault&&diag::entryAt(0)->detail==5);
  unsigned writes=EEPROM.writes;
  for(int i=0;i<14;i++){diag::enqueue(diag::Mode,byte(i));diag::service(clockMs);}
  assert(diag::size==10&&!diag::entryAt(10));
  for(byte i=0;i<10;i++)assert(diag::entryAt(i)->detail==13-i);
  assert(EEPROM.writes==writes&&alarm==5&&diag::fault.water==320);
  diag::clearJournal();assert(!diag::entryAt(0)&&diag::fault.limit==80&&alarm==5);
  assert(EEPROM.writes==writes);

  clockMs=40;controls(clockMs);
  pin[42]=0;clockMs=50;controls(clockMs);clockMs=80;controls(clockMs);
  assert(alarm==5&&buzzer::muted&&!buzzer::on);
  protection(100);pin[31]=0;protection(101);protection(2100);
  assert(alarm==5);
  protection(2101);
  assert(!alarm&&!running()&&!buzzer::muted&&diag::entryAt(0)->code==diag::Reset);

  mode=MAN;cutoff=80;coolant4=327;kRead=true;lastK=clockMs;
  trip(2);
  cutoff=90;coolant4=180;
  assert(diag::fault.water==327&&diag::fault.limit==80);
  char row[90]={};
  renderFault(row,sizeof row,2,"");assert(strstr(row,"81.75"));
  renderFault(row,sizeof row,3,"");assert(strstr(row,"80.00"));
  renderFault(row,sizeof row,4,"");assert(strstr(row,"1.75"));
  renderFault(row,sizeof row,5,"");assert(strstr(row,"45.00"));
  assert(diag::entryAt(0)->code==diag::Fault&&diag::entryAt(0)->water==327&&diag::entryAt(0)->stage==80);

  // Old diagnostic bytes, including a committed RU8.6 alarm record,
  // are ignored and left intact when booting the new settings-only design.
  const byte legacyFault[]={0xa7,1,0,0,0,2,0x1f,0x9b};
  memcpy(EEPROM.bytes+144,legacyFault,sizeof legacyFault);
  MockEEPROM retained=EEPROM;
  setup();
  assert(!alarm&&state==State::SelfTest&&!running());
  assert(diag::fault.water==INT16_MIN&&diag::entryAt(0)->code==diag::Boot);
  assert(diag::size==1&&diag::entryAt(0)->seq==1);
  assert(EEPROM.writes==retained.writes&&!memcmp(EEPROM.bytes,retained.bytes,sizeof EEPROM.bytes));
  buzzer::clear();buzzer::play(buzzer::Start,UINT32_MAX-40);
  assert(buzzer::on);buzzer::service(49,false,false);assert(!buzzer::on);
  buzzer::service(139,false,false);assert(buzzer::on);
  buzzer::service(229,false,false);assert(buzzer::signal==buzzer::Silent);
  puts("Volatile journal and faults, old alarm bytes untouched, buzzer OK");
}
