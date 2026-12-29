#pragma once
#include <EEPROM.h>
#ifdef __AVR__
#include <avr/eeprom.h>
#endif

namespace storage {
constexpr int settingsEnd=160, alarmBase=160, statsBase=192, faultBase=933, journalBase=960, end=4096;
constexpr byte marker=0xa7;
bool ready(){
#ifdef __AVR__
  return eeprom_is_ready();
#else
  return true;
#endif
}
template<class Record> uint16_t crc(const Record& record){
  uint16_t value=0xffff;
  const byte* data=reinterpret_cast<const byte*>(&record);
  for(byte i=1;i<sizeof record-2;i++){
    value^=uint16_t(data[i])<<8;
    for(byte b=0;b<8;b++)value=(value&0x8000)?(value<<1)^0x1021:value<<1;
  }
  return value;
}
bool newer(uint32_t a,uint32_t b){return a!=b && uint32_t(a-b)<0x80000000UL;}

// Treat erased EEPROM and EEPROM initialized to zero as blank.
bool blank(int begin,int end){
  byte fill=EEPROM.read(begin);
  if(fill!=0 && fill!=0xff)return false;
  for(int p=begin+1;p<end;p++)if(EEPROM.read(p)!=fill)return false;
  return true;
}
template<class Record,int base,int count,byte writing=0> struct Ring {
  static_assert(base+count*sizeof(Record)<=end,"EEPROM bounds");
  int head=-1;
  uint32_t seq=0;
  Record pending{};
  byte step=0;
  bool failed=false;

  int address(int slot) const {return base+slot*sizeof(Record);}
  bool read(int slot,Record& record) const {
    EEPROM.get(address(slot),record);
    return record.mark==marker && record.crc==crc(record);
  }
  bool load(Record& latest){
    head=-1;seq=0;step=0;failed=false;
    for(int slot=0;slot<count;slot++){
      Record record;
      if(read(slot,record)&&(head<0||newer(record.seq,seq))){
        latest=record;head=slot;seq=record.seq;
      }
    }
    return head>=0;
  }
  void start(Record record){
    record.mark=marker;record.seq=seq+1;record.crc=crc(record);
    pending=record;step=1;failed=false;
  }
  void service(){
    if(!step || !ready())return;
    int slot=(head+1)%count, addr=address(slot);
    if(step==1)EEPROM.update(addr,writing);
    else if(step<=sizeof pending){
      byte offset=step-1;
      EEPROM.update(addr+offset,reinterpret_cast<const byte*>(&pending)[offset]);
    }else if(step==sizeof pending+1)EEPROM.update(addr,marker);
    else{
      Record check;
      failed=!read(slot,check)||memcmp(&check,&pending,sizeof check)!=0;
      if(!failed){head=slot;seq=pending.seq;}
      step=0;return;
    }
    ++step;
  }
};
}
