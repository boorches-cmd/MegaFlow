#pragma once
struct MockEEPROM {
  byte bytes[4096];
  unsigned writes=0;
  bool broken=false;
  MockEEPROM(){memset(bytes,0xff,sizeof bytes);}
  void update(int p,byte v){
    assert(p>=0 && p<88);
    if(!broken && bytes[p]!=v){bytes[p]=v;++writes;}
  }
  template<class T> void get(int p,T& v){
    assert(p>=0 && p+sizeof v<=88);
    memcpy(&v,bytes+p,sizeof v);
  }
} EEPROM;
