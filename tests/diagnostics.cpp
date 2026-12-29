#include "Board.h"

void drain(){
  for(int i=0;i<200;i++)diag::service(clockMs);
  assert(!diag::size&&!diag::journal.step);
}
int main(){
  setup();drain();
  mode=DEMO;cutoff=80;testK=80;
  trip(5);drain();
  diag::Entry entry;
  assert(diag::entryAt(0,entry)&&entry.code==diag::Fault&&entry.detail==5);
  testK=45;setup();assert(alarm==5&&testK==80&&!running());
  clockMs=40;controls(clockMs);
  pin[42]=0;clockMs=50;controls(clockMs);
  clockMs=80;controls(clockMs);
  assert(alarm==5&&buzzer::muted&&!buzzer::on);
  testK=79;protection(100);pin[31]=0;protection(101);protection(2100);
  assert(alarm==5);
  protection(2101);assert(!alarm&&!running()&&!buzzer::muted);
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
  trip(5);diag::latch.start({0,0,0,0,0});diag::latch.service();
  setup();assert(alarm==6&&!running());
  buzzer::clear();buzzer::play(buzzer::Start,UINT32_MAX-40);
  assert(buzzer::on);buzzer::service(49,false,false);assert(!buzzer::on);
  buzzer::service(139,false,false);assert(buzzer::on);
  buzzer::service(229,false,false);assert(buzzer::signal==buzzer::Silent);
  puts("RU7.2 diagnostics, journal and buzzer OK");
}
