#pragma once

// D34 remains available for existing installations. A0 is always sampled.
int irRaw=-1,irLevel=0;
constexpr int defaultIrThreshold=512,defaultIrHysteresis=16;
int irThreshold=defaultIrThreshold,irHysteresis=defaultIrHysteresis;
bool analogFlameInput=false,irBelow=false,irControl=true;
constexpr uint32_t irSamplePeriod=10,irMaxAge=50,irProveDelay=500;
uint32_t irSampleAt=0,litAt=0;
bool analogSignal=false,analogBackground=false;
bool dark=false,light=false,proved=false;
byte analogSamples=0;

void resetFlame(){
  irRaw=-1;
  analogSignal=analogBackground=false;
  analogSamples=0;
  dark=light=proved=false;
}
bool freshIR(uint32_t now){return irRaw>=0&&now-irSampleAt<irMaxAge;}
void sampleFlame(uint32_t now){
  irLevel=digitalRead(IR);
  if(irRaw>=0&&now-irSampleAt<irSamplePeriod)return;
  if(!freshIR(now)){
    analogSignal=analogBackground=false;
    analogSamples=0;
    if(analogFlameInput)dark=light=proved=false;
  }
  irRaw=analogRead(A0);
  irSampleAt=now;
  bool present=irBelow?irRaw<irThreshold:irRaw>irThreshold;
  if(!present){
    analogSignal=false;
    analogSamples=0;
    // Hysteresis requires a clear background before re-arming. It never
    // extends an existing flame indication beyond the loss threshold.
    int background=irBelow?min(1023,irThreshold+irHysteresis):max(0,irThreshold-irHysteresis);
    analogBackground=irBelow?irRaw>=background:irRaw<=background;
  }else{
    analogBackground=false;
    if(!analogSignal&&++analogSamples>=3)analogSignal=true;
  }
}
bool flameConfigured(){return analogFlameInput||polarity>=0;}
void checkFlame(uint32_t now){
  bool usable=flameConfigured()&&(!analogFlameInput||freshIR(now));
  bool signal=usable&&(analogFlameInput?analogSignal:irLevel==polarity);
  if(!signal){
    // Candidates suppressed by the analog filter are not background.
    if(!usable||(analogFlameInput&&light))dark=false;
    if(usable&&(!analogFlameInput||analogBackground))dark=true;
    light=proved=false;
  }else if(dark){
    if(!light){litAt=now;light=true;}
    proved=now-litAt>=irProveDelay;
  }
}
