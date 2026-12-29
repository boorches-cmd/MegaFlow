// Mega 2560. RU8.6. Силовые команды выключены при включении контроллера.
#include <Arduino.h>
#include <avr/wdt.h>
#include "ResetCause.h"
#include "Panel.h"
#include "Sensors.h"
#include "Text.h"
#include "Drivers.h"
int nightMode=0;
#include "Buzzer.h"
int airTrim=0,waterTrim=0,animations=1;
int airTarget=22,waterTarget=60,cutoff=100,polarity=-1;
int fminPct=10,fmaxPct=90,pminPct=10,pmaxPct=90;
#include "Stages.h"
bool enabled[2]={true,true};
#include "Flame.h"
bool autoWithoutIrConfirmed=false;
const byte HOME=0, MENU=1, TEMPS=2, LIMITS=3, SENS=4, TABLE=5, REG=6, SERVICE=7, JOURNAL=8, GRAPHS=9, STATS=10, PROTECT=11, DISPLAY_PAGE=12, SOUND=13, SYSTEM=14, FLAME=15;
const byte MAN=0,AUTO_VIEW=1,DEMO=2;
byte mode=MAN,page=HOME,cursor=0,alarm=0;
int edit=-1,manualF=0,manualP=0,fan=0,pump=0,goalF=0,goalP=0;
int testA=18,testK=45;
bool rampDone=false;
enum class State : byte { SelfTest, Standby, WaitIR, Simulating, Fault };
State state=State::SelfTest;
bool running(){return state==State::WaitIR || state==State::Simulating;}
bool waiting(){return state==State::WaitIR;}
bool watching=false,keepTemperatureChecks=false;
bool inheritedFan=false,inheritedPump=false;
int transferFan=0,transferPump=0;
int manualFanGoal(){return inheritedFan?transferFan:manualF;}
int manualPumpGoal(){return inheritedPump?transferPump:manualP;}
bool resetReady=false,resetting=false;
uint32_t resetAt,began,fanAt,pumpAt;
enum Key : byte { MenuKey, OkKey, StartKey, EncoderOne, EncoderTwo };
const byte keys[]={38,42,30,43,29};
constexpr byte stopPin=31;
bool stopPressed(){return !digitalRead(stopPin);}
MotorOutput fanOutput={5,6,22,23,0};
MotorOutput pumpOutput={7,8,24,25,0};
const byte outs[]={22,23,24,25,5,6,7,8};
constexpr byte valveRelayPin=39;
void applyValveRelay();
void disableOutputs(){
  pumpOutput.apply(0);
  fanOutput.apply(0);
}
int shownFan(){return mode==DEMO?fan:fanOutput.percent;}
int shownPump(){return mode==DEMO?pump:pumpOutput.percent;}
const char* note=nullptr;
uint32_t noteAt;
bool hasNote=false;
void info(const char* x){note=x;noteAt=millis();hasNote=true;}
#include "Persistence.h"
#include "Settings.h"
int airValue(){return air10+10*airTrim;}
int waterValue(){return coolant4+4*waterTrim;}
bool validK(uint32_t t){return kRead&&coolant4>0&&t-lastK<800UL;}
bool validA(uint32_t t){return air10>=0&&t-lastAir<3500UL;}
bool autoSensorsEnabled(){return enabled[0]&&enabled[1];}
bool autoFlameProved(uint32_t t){
  return irControl?proved&&(!analogFlameInput||freshIR(t)):autoWithoutIrConfirmed;
}
int cutoffWater(){return max(coolant4,waterValue());}
#include "Diagnostics.h"
bool valveCloseRequested(){return (alarm!=0&&alarm!=5)||diag::latchError;}
void applyValveRelay(){digitalWrite(valveRelayPin,valveCloseRequested()?HIGH:LOW);}
#include "Statistics.h"
#include "History.h"
void cancelDialog();
void home(){page=HOME;cursor=0;hasNote=false;cancelDialog();}
void stopRun(){
  disableOutputs();
  if(running()){
    stats::record(diag::Stop);
    diag::enqueue(diag::Stop);
    buzzer::play(buzzer::Stop,millis());
  }
  watching=keepTemperatureChecks=false;
  inheritedFan=inheritedPump=autoHandoff=false;
  state=alarm?State::Fault:State::Standby;
  fan=pump=goalF=goalP=stage=0;
}
void trip(byte why){
  disableOutputs();
  stats::record(diag::Fault);
  diag::captureFault(why);
  alarm=why;
  applyValveRelay();
  stopRun();home();
  diag::persistAlarm(why);
  buzzer::clear();buzzer::play(buzzer::Fault,millis());
  resetReady=resetting=false;
}
bool startupReady(uint32_t now){
  if(config::blocked()||diag::latchError)return false;
  if(mode==DEMO)return cutoff>waterTarget;
  if(mode==AUTO_VIEW&&(!autoSensorsEnabled()||!validA(now)||cutoff<=waterTarget||
                      (irControl&&!flameConfigured())))return false;
  return !enabled[1]||(cutoff&&validK(now)&&cutoffWater()<4*cutoff);
}
void protection(uint32_t t){
  checkFlame(t);
  if(state==State::SelfTest&&startupReady(t))state=State::Standby;
  if(running() && mode!=DEMO){
    if(enabled[1] && cutoff && !validK(t))trip(1);
    else if(enabled[1] && cutoff && cutoffWater()>=4*cutoff)trip(2);
    else if(mode==AUTO_VIEW && watching && irControl && !autoFlameProved(t))trip(3);
    else if((mode==AUTO_VIEW||keepTemperatureChecks)&&(!validA(t)||!validK(t)))trip(4);
  }
  if(!alarm&&!diag::latchError)return;
  if(!stopPressed()){resetReady=true;resetting=false;return;}
  if(!resetReady)return;
  if(!resetting){resetting=true;resetAt=t;}
  if(t-resetAt>=2000UL && !diag::clearing){
    resetReady=resetting=false;
    diag::clearAlarm();
  }
}
// Observe stable press and release. A button held during reset is ignored.
struct ButtonState {
  bool raw[sizeof keys],stable[sizeof keys],armed[sizeof keys],pressed[sizeof keys],released[sizeof keys];
  uint32_t at[sizeof keys],downAt[sizeof keys];
} buttons{};
void scanKeys(uint32_t t){
  for(byte i=0;i<sizeof keys;i++){
    bool down=!digitalRead(keys[i]);
    buttons.pressed[i]=buttons.released[i]=false;
    if(buttons.raw[i]!=down){buttons.raw[i]=down;buttons.at[i]=t;}
    if(i==StartKey&&(alarm||diag::latchError||state==State::SelfTest||page!=HOME||stopPressed()))buttons.armed[i]=false;
    if(t-buttons.at[i]<30)continue;
    if(!down&&i==StartKey&&(alarm||diag::latchError||state==State::SelfTest||page!=HOME||stopPressed()))continue;
    if(buttons.stable[i]!=down){
      buttons.stable[i]=down;
      if(down){buttons.pressed[i]=buttons.armed[i];buttons.downAt[i]=t;buttons.armed[i]=false;}
      else{buttons.released[i]=true;buttons.armed[i]=true;}
    }else if(!down)buttons.armed[i]=true;
  }
}
void startRun(uint32_t t){
  if(state!=State::Standby||page!=HOME||stopPressed())return;
  if(config::blocked()||diag::latchError){info(UI("ПАМЯТЬ / ПУСК ЗАПРЕЩЕН"));return;}
  bool waitIR=false;
  if(mode==MAN){
    if(enabled[1] && !cutoff){info(UI("ЗАДАЙТЕ ОТСЕЧКУ"));return;}
    if(enabled[1] && !validK(t)){trip(1);return;}
    if(enabled[1] && cutoffWater()>=4*cutoff){trip(2);return;}
  }else{
    if(!cutoff||cutoff<=waterTarget){info(UI("ПРОВЕРЬТЕ ОТСЕЧКУ"));return;}
    if(mode==AUTO_VIEW&&irControl&&!flameConfigured()){info(UI("НАСТРОЙТЕ ВХОД ИК"));return;}
    if(mode==AUTO_VIEW&&(!validA(t)||!validK(t)||!autoSensorsEnabled())){
      info(UI("ПРОВЕРЬТЕ ДАТЧИКИ"));return;
    }
    int k=mode==DEMO?testK*4:waterValue();
    if((mode==DEMO?k:cutoffWater())>=4*cutoff){trip(mode==DEMO?5:2);return;}
    if(mode==AUTO_VIEW&&!irControl&&!autoWithoutIrConfirmed)return;
    waitIR=mode==AUTO_VIEW&&irControl&&!autoFlameProved(t);
    if(!waitIR)calculate(t,mode==DEMO?testA*10:airValue(),k,true);
  }
  state=waitIR?State::WaitIR:State::Simulating;
  watching=mode==AUTO_VIEW&&!waitIR;
  rampDone=false;hasNote=false;began=fanAt=pumpAt=t;
  if(mode==MAN&&manualP&&enabled[1])pump=60;
  stats::record(diag::Start);
  diag::enqueue(diag::Start);
  buzzer::play(buzzer::Start,t);
}
bool selectRunMode(int next,uint32_t t,bool allowWithoutIr=false){
  if(next==AUTO_VIEW&&!irControl&&!allowWithoutIr)return false;
  if(next==AUTO_VIEW&&!autoSensorsEnabled()){
    info(UI("ПРОВЕРЬТЕ ДАТЧИКИ"));return false;
  }
  if(!running()){
    if(next!=mode){mode=next;diag::enqueue(diag::Mode);}
    autoWithoutIrConfirmed=mode==AUTO_VIEW&&!irControl;
    return true;
  }
  if(next==mode)return true;
  if(waiting() || mode==DEMO || next==DEMO){
    info(UI("СНАЧАЛА СТОП"));return false;
  }
  if(next==AUTO_VIEW){
    if(!validA(t)||!validK(t)||
       cutoff<=waterTarget||(irControl&&(!flameConfigured()||!autoFlameProved(t)))){
      info(UI("АВТО НЕДОСТУПЕН"));return false;
    }
    transferFan=fan;transferPump=pump;
    stage=0;
    for(int n=1;n<=6;n++){
      if(level(fminPct,fmaxPct,n)>fan || level(pminPct,pmaxPct,n)>pump)break;
      stage=n;
    }
    changeAt=t;warming=limited=atTarget=false;
    autoHandoff=true;watching=true;
  }else{
    inheritedFan=inheritedPump=true;
    transferFan=fan;transferPump=pump;
    autoHandoff=false;rampDone=true;fanAt=pumpAt=t;
    keepTemperatureChecks=true;watching=false;
    stage=0;
  }
  mode=next;
  autoWithoutIrConfirmed=mode==AUTO_VIEW&&!irControl;
  diag::enqueue(diag::Mode);
  return true;
}
void advance(uint32_t t){
  if(!running())return;
  if(mode!=MAN){
    if(mode==AUTO_VIEW&&irControl&&!flameConfigured()){info(UI("НАСТРОЙТЕ ВХОД ИК"));return;}
    int k=mode==DEMO?testK*4:waterValue();
    if(k>=cutoff*4){trip(mode==DEMO?5:2);return;}
    if(waiting()){
      if(!autoFlameProved(t))return;
      state=State::Simulating;watching=true;
      calculate(t,airValue(),k,true);
    }
    calculate(t,mode==DEMO?testA*10:airValue(),k,false);
    int f=level(fminPct,fmaxPct,stage),p=level(pminPct,pmaxPct,stage);
    if(autoHandoff){
      if(stage==1 && (atTarget||limited)){
        transferFan=min(transferFan,f);
        transferPump=min(transferPump,p);
      }
      f=transferFan;p=transferPump;
    }
    fan=goalF=f;pump=goalP=p;
    return;
  }
  goalF=manualFanGoal();goalP=manualPumpGoal();
  if(!enabled[1])goalP=0;
  if(!goalP){
    pump=0;
  }else if(!rampDone && t-began<=2000UL){
    uint32_t u=t-began;
    pump=(60UL*(2000-u)+goalP*u+1000)/2000;
  }else if(t-pumpAt>=80){
    rampDone=true;pumpAt=t;pump+=constrain(goalP-pump,-2,2);
  }
  if(!goalF)fan=0;
  else if(t-fanAt>=80){fanAt=t;fan+=constrain(goalF-fan,-2,2);}
}
// Apply the physical envelope only after calculating and checking conditions.
void applyPowerOutputs(uint32_t now){
  if(stopPressed()&&running()){stopRun();home();return;}
  if(alarm||diag::latchError||state!=State::Simulating||(mode!=MAN&&mode!=AUTO_VIEW)){
    disableOutputs();return;
  }
  if(enabled[1]){
    if(!cutoff){stopRun();return;}
    if(!validK(now)){trip(1);return;}
    if(cutoffWater()>=4*cutoff){trip(2);return;}
  }
  if(mode==AUTO_VIEW){
    if(!autoSensorsEnabled()||cutoff<=waterTarget){stopRun();return;}
    if(!autoFlameProved(now)){
      if(irControl)trip(3);
      else stopRun();
      return;
    }
  }
  if((mode==AUTO_VIEW||keepTemperatureChecks)&&(!enabled[0]||!validA(now))){trip(4);return;}
  // The simulated 60% startup value must not exceed the selected target
  // on the real pump. Zero always means off, outside the working envelope.
  int demand=mode==MAN?min(pump,manualPumpGoal()):pump;
  // Keep the approved physical envelope in addition to the configured limits.
  int appliedPump=enabled[1]&&demand>0?constrain(demand,max(10,pminPct),min(95,pmaxPct)):0;
  if(!appliedPump)pumpOutput.apply(0);
  fanOutput.apply(fan>0?byte(constrain(fan,fminPct,fmaxPct)):0);
  if(appliedPump)pumpOutput.apply(byte(appliedPump));
}
#include "Menu.h"
#include "Telemetry.h"
void setup(){
  for(byte p:outs){digitalWrite(p,LOW);pinMode(p,OUTPUT);}
  fanOutput.percent=pumpOutput.percent=0;
  // Restore the alarm before driving D39 and before slow peripheral startup.
  diag::restoreAlarm();
  applyValveRelay();
  pinMode(valveRelayPin,OUTPUT);
  buzzer::begin();
  for(byte p:keys)pinMode(p,INPUT_PULLUP);
  const byte otherInputs[]={26,27,28,32,stopPin};
  for(byte p:otherInputs)pinMode(p,INPUT_PULLUP);
  Serial.begin(115200);sensorsBegin();lcd::init();
  buttons=ButtonState{};
  state=State::SelfTest;home();cancelDialog();
  resetReady=resetting=autoWithoutIrConfirmed=false;
  resetFlame();
  config::load();
  pinMode(IR,polarity==1?INPUT:INPUT_PULLUP);
  stats::begin(millis());history::begin(millis());
  diag::loadJournal();
  stopRun();
  if(!alarm)state=State::SelfTest;
  wdt_enable(WDTO_1S);
}
bool serviceRetainedAlarm(uint32_t now){
  bool writing=diag::latch.step;
  diag::serviceAlarm();
  if(writing&&!diag::latch.step)applyValveRelay();
  if(diag::resetComplete){
    diag::resetComplete=false;stopRun();home();
    buzzer::clear();buzzer::play(buzzer::Reset,now);
  }
  return writing;
}
void loop(){
  wdt_reset();telemetry::trackLoop(micros());
  if(stopPressed()&&running()){stopRun();home();editing=false;}
  sample(millis(),enabled);
  sampleFlame(millis());uint32_t t=millis();
  stats::tally(t);
  protection(t);controls(t);
  // Recheck after UI processing before advancing the request.
  if(stopPressed()&&running()){stopRun();home();editing=false;}
  advance(t);applyPowerOutputs(millis());stats::sampleState();
  history::service(t);
  if(!serviceRetainedAlarm(t)&&storage::ready())config::service(t);
  diag::service(t);
  telemetry::timing(t);telemetry::service(t);render(t);
}
