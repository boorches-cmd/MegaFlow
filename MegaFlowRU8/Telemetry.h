#pragma once

namespace telemetry {
uint32_t previousStart=0,maxLoopGap=0,lastTiming=0;
bool timingStarted=false;
void trackLoop(uint32_t now){
  if(timingStarted){
    uint32_t elapsed=now-previousStart;
    if(elapsed>maxLoopGap)maxLoopGap=elapsed;
  }
  timingStarted=true;previousStart=now;
}
void timing(uint32_t now){
  if(now-lastTiming<5000UL)return;
  char frame[48];
  int n=format(frame,sizeof frame,UI("@MFT LOOP_MAX_US %lu"),(unsigned long)maxLoopGap);
  if(n>0&&n<int(sizeof frame)&&Serial.availableForWrite()>=n+2){
    Serial.println(frame);lastTiming=now;maxLoopGap=0;
  }
}
// Transmit only. No USB request can change the controller state or arm outputs.
void service(uint32_t now){
  static uint32_t last=0;
  if(now-last<1000UL)return;
  char frame[60];
  int n=format(frame,sizeof frame,UI("@MF1 M%u S%u J%u A%u F%d P%d E%u R%u"),
    mode,byte(state),stage,alarm,fan,pump,byte(external::status(now)),
    external::runningKnown(now)?external::feedback?1:0:2);
  if(n>0&&n<int(sizeof frame)&&Serial.availableForWrite()>=n+2){Serial.println(frame);last=now;}
}
}
