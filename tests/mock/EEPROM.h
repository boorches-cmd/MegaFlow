#pragma once
struct MockEEPROM {
  byte bytes[4096];
  unsigned writes=0;
  bool broken=false;
  MockEEPROM(){memset(bytes,0xff,sizeof bytes);}
  void update(int p,byte v){
    assert(p>=0 && p<4096);
    if(!broken && bytes[p]!=v){bytes[p]=v;++writes;}
  }
  byte read(int p){assert(p>=0 && p<4096);return bytes[p];}
  template<class T> void get(int p,T& v){
    assert(p>=0 && p+sizeof v<=4096);
    memcpy(&v,bytes+p,sizeof v);
  }
} EEPROM;
