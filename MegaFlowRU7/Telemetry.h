#pragma once

namespace telemetry {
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
