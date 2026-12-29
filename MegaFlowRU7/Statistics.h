#pragma once
namespace stats {
struct __attribute__((packed)) Record {
  byte mark;
  uint32_t seq,total,resetAt,virtualRun,modelRun,confirmed,starts,stops,faults;
  uint16_t crc;
};
constexpr int slots=19;
static_assert(storage::statsBase+slots*sizeof(Record)<=storage::journalBase,"Statistics overlaps journal");
storage::Ring<Record,storage::statsBase,slots> store;
Record counts{};
struct Bucket {
  uint16_t total,virtualRun,modelRun,confirmed,starts,stops,faults;
};
Bucket recent[25]{};
byte current=0,hours=0;
byte activity=0;
uint32_t since=0,checkpoint=0,session=0;
bool dirty=false,resetPending=false,memoryError=false;
void begin(uint32_t now){
  counts=Record{};
  bool valid=store.load(counts);
  diag::totalSeconds=counts.total;
  memset(recent,0,sizeof recent);current=hours=activity=0;
  since=now;checkpoint=counts.total;session=0;
  dirty=resetPending=memoryError=false;
  if(!valid){
    for(int p=storage::statsBase;p<store.address(slots);p++){
      if(EEPROM.read(p)!=0xff){memoryError=true;break;}
    }
  }
}
void tally(uint32_t now){
  uint32_t seconds=(now-since)/1000UL;
  if(!seconds)return;
  since+=seconds*1000UL;
  counts.total+=seconds;diag::totalSeconds=counts.total;
  if(activity==1)counts.virtualRun+=seconds;
  if(activity==2)counts.modelRun+=seconds;
  if(activity)session+=seconds;
  // Count only fresh, positively confirmed feedback. A stalled poll or lost
  // transport cannot turn an old sample into new equipment runtime.
  bool confirmed=seconds==1&&external::runningKnown(now)&&external::feedback;
  if(confirmed)++counts.confirmed;
  if(seconds>=25UL*3600){memset(recent,0,sizeof recent);current=hours=0;seconds=24UL*3600;}
  while(seconds){
    Bucket& bucket=recent[current];
    uint16_t part=min(seconds,uint32_t(3600-bucket.total));
    bucket.total+=part;
    if(activity==1)bucket.virtualRun+=part;
    if(activity==2)bucket.modelRun+=part;
    if(confirmed)bucket.confirmed+=part;
    seconds-=part;
    if(bucket.total==3600){
      current=(current+1)%25;recent[current]=Bucket{};
      if(hours<24)++hours;
    }
  }
}
void sampleState(){
  activity=waiting()?3:state!=State::Simulating?0:mode==DEMO?2:1;
}
void record(byte code){
  Bucket& b=recent[current];
  if(code==diag::Start){++counts.starts;if(b.starts<UINT16_MAX)++b.starts;session=0;}
  else if(code==diag::Stop){++counts.stops;if(b.stops<UINT16_MAX)++b.stops;}
  else if(code==diag::Fault){++counts.faults;if(b.faults<UINT16_MAX)++b.faults;}
  else return;
  dirty=true;
}
Record lastDay(){
  Record sum{};
  for(byte age=0;age<=hours;age++){
    const Bucket& b=recent[(current+25-age)%25];
    uint16_t weight=hours==24&&age==hours?3600-recent[current].total:3600;
    sum.total+=uint32_t(b.total)*weight/3600;
    sum.virtualRun+=uint32_t(b.virtualRun)*weight/3600;
    sum.modelRun+=uint32_t(b.modelRun)*weight/3600;
    sum.confirmed+=uint32_t(b.confirmed)*weight/3600;
    sum.starts+=uint32_t(b.starts)*weight/3600;
    sum.stops+=uint32_t(b.stops)*weight/3600;
    sum.faults+=uint32_t(b.faults)*weight/3600;
  }
  return sum;
}
void reset(){
  // Keep operating time monotonic for journal timestamps.
  counts.resetAt=counts.total;
  counts.virtualRun=counts.modelRun=counts.confirmed=counts.starts=counts.stops=counts.faults=0;
  memset(recent,0,sizeof recent);current=hours=0;
  session=0;dirty=resetPending=true;
}
void service(){
  if(!store.step && (resetPending || (dirty&&counts.total-checkpoint>=60) || counts.total-checkpoint>=300)){
    store.start(counts);
    dirty=resetPending=false;checkpoint=counts.total;
  }
  bool busy=store.step;
  store.service();
  if(busy&&!store.step&&store.failed)memoryError=true;
}
}
