#pragma once
#include "Persistence.h"
#include "Buzzer.h"

namespace diag {
enum Event : byte { Cleared=1, Boot, Start, Stop, AirBad, WaterBad, Mode, Reset, Fault, External };
const char* eventText(byte code){
  switch(code){
    case Boot:return "ПЕРЕЗАПУСК";
    case Start:return "ПУСК";
    case Stop:return "ОСТАНОВКА";
    case AirBad:return "ОШИБКА ВОЗДУХА";
    case WaterBad:return "ОШИБКА АНТИФРИЗА";
    case Mode:return "СМЕНА РЕЖИМА";
    case Reset:return "СБРОС АВАРИИ";
    case Fault:return "АВАРИЯ";
    case External:return "ВНЕШНЯЯ БЛОКИРОВКА";
    default:return "НЕТ ЗАПИСЕЙ";
  }
}
struct __attribute__((packed)) Alarm {
  byte mark;
  uint32_t seq;
  byte code,limit;
  uint16_t crc;
};
struct __attribute__((packed)) Entry {
  byte mark;
  uint32_t seq,total,uptime;
  int16_t air,water;
  byte code,detail,mode,stage;
  uint16_t crc;
};
constexpr int capacity=(storage::end-storage::journalBase)/sizeof(Entry);
static_assert(storage::alarmBase+2*sizeof(Alarm)<=storage::statsBase,"Alarm overlaps statistics");
storage::Ring<Alarm,storage::alarmBase,2> latch;
storage::Ring<Entry,storage::journalBase,capacity> journal;
Entry queue[6];
byte next=0,size=0,faultLimit=0;
bool journalError=false;
uint32_t clearedAt=0;
bool cleared=false;
uint32_t bootSeconds=0,totalSeconds=0,lastSecond=0;
bool airBad=false,waterBad=false;
void enqueue(byte code,byte detail=0){
  if(size==sizeof(queue)/sizeof(queue[0])){journalError=true;return;}
  uint32_t now=millis();
  int16_t a=mode==DEMO?testA*10:enabled[0]&&validA(now)?airValue():INT16_MIN;
  int16_t k=mode==DEMO?testK*4:enabled[1]&&validK(now)?waterValue():INT16_MIN;
  queue[(next+size)%6]={0,0,totalSeconds,bootSeconds,a,k,code,detail,mode,byte(stage)};
  ++size;
}
bool persistAlarm(byte code,byte limit){
  if(!latch.commit({0,0,code,limit,0}))return false;
  faultLimit=limit;
  return true;
}
void restoreAlarm(){
  Alarm saved{};
  bool hasAlarm=latch.load(saved);
  alarm=hasAlarm?saved.code:0;
  faultLimit=hasAlarm?saved.limit:0;
  for(int slot=0;slot<2;slot++){
    Alarm check;
    if(!latch.read(slot,check)){
      for(byte i=0;i<sizeof check;i++)if(EEPROM.read(latch.address(slot)+i)!=0xff)alarm=6;
    }
  }
  if(alarm>7 || (alarm==5&&!faultLimit))alarm=6;
  if(alarm==5)testK=max(testK,int(faultLimit));
}
void loadJournal(){
  Entry last;
  journal.load(last);
  cleared=false;
  for(int slot=0;slot<capacity;slot++){
    Entry entry;
    if(journal.read(slot,entry)&&entry.code==Cleared&&(!cleared||storage::newer(entry.seq,clearedAt))){
      clearedAt=entry.seq;cleared=true;
    }
  }
  next=size=0;journalError=false;
  airBad=waterBad=false;
  bootSeconds=0;lastSecond=millis();
  buzzer::clear();
  enqueue(Boot,resetFlags);
  buzzer::play(alarm?buzzer::Fault:buzzer::Boot,millis());
}
bool entryAt(int age,Entry& entry){
  if(journal.head<0)return false;
  for(int i=0;i<capacity;i++){
    int slot=(journal.head+capacity-i)%capacity;
    if(!journal.read(slot,entry))continue;
    if(cleared && !storage::newer(entry.seq,clearedAt))break;
    if(!age--)return true;
  }
  return false;
}
struct JournalPreview {
  Entry entry{};
  uint32_t generation=0;
  int age=-1,remaining=0,offset=0;
  bool found=false,pending=false;
  void update(int requested){
    if(age!=requested||generation!=journal.seq){
      age=requested;generation=journal.seq;remaining=age;offset=0;
      found=false;pending=journal.head>=0;
    }
    if(!pending||!storage::ready())return;
    for(byte read=0;read<4 && offset<capacity;read++){
      int slot=(journal.head+capacity-offset++)%capacity;
      if(!journal.read(slot,entry))continue;
      if(cleared&&!storage::newer(entry.seq,clearedAt)){pending=false;return;}
      if(!remaining--){found=true;pending=false;return;}
    }
    if(offset==capacity)pending=false;
  }
};
void service(uint32_t now){
  uint32_t seconds=(now-lastSecond)/1000UL;
  bootSeconds+=seconds;lastSecond+=seconds*1000UL;
  if(bootSeconds>=4){
    bool a=enabled[0]&&!validA(now),k=enabled[1]&&!validK(now);
    if(a&&!airBad)enqueue(AirBad);
    if(k&&!waterBad)enqueue(WaterBad);
    airBad=a;waterBad=k;
  }
  buzzer::service(now,alarm,airBad||waterBad);
  if(!journal.step&&size){
    journal.start(queue[next]);next=(next+1)%6;--size;
  }
  if(journal.step){
    journal.service();
    if(!journal.step){
      journalError|=journal.failed;
      if(!journal.failed&&journal.pending.code==Cleared){cleared=true;clearedAt=journal.seq;}
      if(cleared && journal.seq-clearedAt>=capacity)cleared=false;
    }
  }
}
}
