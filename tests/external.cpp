#include "Board.h"
int main(){
  setup();assert(external::status(0)==external::Status::Absent);
  assert(!external::runningKnown(0)&&!running()&&!fan&&!pump);
  cutoff=80;manualF=50;air10=200;coolant4=180;kRead=true;
  clockMs=UINT32_MAX-1000;lastK=lastAir=clockMs;
  // Cold calculations can run with no adapter, but cannot drive any pin.
  startRun(clockMs);assert(running());advance(clockMs+80);
  for(byte p:outs)assert(!pin[p]);
  stopRun();
  external::report(true,true,clockMs);
  stats::begin(clockMs);
  startRun(clockMs);assert(running());
  clockMs+=1000;lastK=lastAir=clockMs;stats::tally(clockMs);
  assert(stats::counts.confirmed==1&&stats::counts.virtualRun==0);
  clockMs+=1000;lastK=lastAir=clockMs;stats::tally(clockMs);protection(clockMs);
  assert(external::status(clockMs)==external::Status::Stale&&alarm==7&&!running());
  assert(!fan&&!pump&&stats::counts.confirmed==1);
  // Same timestamp as the original frame after a full 32-bit rollover.
  assert(external::status(UINT32_MAX-1000)==external::Status::Stale);
  assert(!external::runningKnown(UINT32_MAX-1000));
  protection(clockMs+2200);assert(!resetReady);
  pin[31]=1;external::report(true,false,clockMs);protection(clockMs+1);
  pin[31]=0;protection(clockMs+2);
  external::report(true,false,clockMs+1900);protection(clockMs+2002);
  assert(!alarm&&!running());
  pin[31]=1;external::report(false,false,clockMs+2100);protection(clockMs+2100);
  assert(alarm==7&&!running());
  setup();assert(alarm==7&&!running()&&external::status(clockMs)==external::Status::Absent);
  for(byte p:outs)assert(!pin[p]);
  puts("RU8.0 external status, timeout, wrap and restart OK");
}
