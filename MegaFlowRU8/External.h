#pragma once

namespace external {
enum class Status : byte { Absent, Permitted, Blocked, Stale };
constexpr uint32_t freshnessMs=2000; // Transport watchdog for the cold fixture.
bool bound=false,received=false,permit=false,feedback=false;
uint32_t receivedAt=0;
void begin(){bound=received=permit=feedback=false;receivedAt=0;}
// Internal adapter boundary. The released sketch has no physical input adapter.
// The caller must supply a validated frame from a separately evaluated interface.
void report(bool permission,bool confirmedRunning,uint32_t now){
  bound=received=true;permit=permission;feedback=confirmedRunning;receivedAt=now;
}
void expire(uint32_t now){
  // Once stale, the sample stays invalid through later millis() wraps.
  if(received&&now-receivedAt>=freshnessMs)received=permit=feedback=false;
}
Status status(uint32_t now){
  expire(now);
  if(!bound)return Status::Absent;
  if(!received)return Status::Stale;
  return permit?Status::Permitted:Status::Blocked;
}
bool inhibits(uint32_t now){
  Status current=status(now);
  return current==Status::Blocked||current==Status::Stale;
}
bool runningKnown(uint32_t now){
  expire(now);
  return received;
}
}
