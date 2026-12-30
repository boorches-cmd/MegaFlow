// Mega 2560. RU8.6.3. Силовые команды выключены при включении контроллера.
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
constexpr int pumpSafeMin=10,pumpSafeMax=95;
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
bool valveCloseRequested(){return alarm!=0&&alarm!=5;}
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
  buzzer::clear();buzzer::play(buzzer::Fault,millis());
  resetReady=!stopPressed();resetting=false;
}
byte waterFault(uint32_t now){
  if(!enabled[1]||!cutoff)return 0;
  if(!validK(now))return 1;
  return cutoffWater()>=4*cutoff?2:0;
}
bool startupReady(uint32_t now){
  if(config::blocked())return false;
  if(mode==DEMO)return cutoff>waterTarget;
  if(mode==AUTO_VIEW&&(!autoSensorsEnabled()||!validA(now)||cutoff<=waterTarget||
                      (irControl&&!flameConfigured())))return false;
  return !enabled[1]||(cutoff&&!waterFault(now));
}
void protection(uint32_t t){
  checkFlame(t);
  if(state==State::SelfTest&&startupReady(t))state=State::Standby;
  if(!alarm)return;
  if(!stopPressed()){resetReady=true;resetting=false;return;}
  if(!resetReady)return;
  if(!resetting){resetting=true;resetAt=t;}
  if(t-resetAt>=2000UL){
    resetReady=resetting=false;
    diag::enqueue(diag::Reset,alarm);
    alarm=0;
    applyValveRelay();
    stopRun();home();
    buzzer::clear();buzzer::play(buzzer::Reset,t);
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
    if(i==StartKey&&(alarm||state==State::SelfTest||page!=HOME||stopPressed()))buttons.armed[i]=false;
    if(t-buttons.at[i]<30)continue;
    if(!down&&i==StartKey&&(alarm||state==State::SelfTest||page!=HOME||stopPressed()))continue;
    if(buttons.stable[i]!=down){
      buttons.stable[i]=down;
      if(down){buttons.pressed[i]=buttons.armed[i];buttons.downAt[i]=t;buttons.armed[i]=false;}
      else{buttons.released[i]=true;buttons.armed[i]=true;}
    }else if(!down)buttons.armed[i]=true;
  }
}
void startRun(uint32_t t){
  if(state!=State::Standby||page!=HOME||stopPressed())return;
  if(config::blocked()){info(UI("ПАМЯТЬ / ПУСК ЗАПРЕЩЕН"));return;}
  bool waitIR=false;
  if(mode==MAN){
    if(enabled[1] && !cutoff){info(UI("ЗАДАЙТЕ ОТСЕЧКУ"));return;}
    if(byte fault=waterFault(t)){trip(fault);return;}
  }else{
    if(!cutoff||cutoff<=waterTarget){info(UI("ПРОВЕРЬТЕ ОТСЕЧКУ"));return;}
    if(mode==AUTO_VIEW&&irControl&&!flameConfigured()){info(UI("НАСТРОЙТЕ ВХОД ИК"));return;}
    if(mode==AUTO_VIEW&&(!validA(t)||!validK(t)||!autoSensorsEnabled())){
      info(UI("ПРОВЕРЬТЕ ДАТЧИКИ"));return;
    }
    int k=mode==DEMO?testK*4:waterValue();
    if(mode==DEMO){
      if(k>=4*cutoff){trip(5);return;}
    }else if(byte fault=waterFault(t)){trip(fault);return;}
    if(mode==AUTO_VIEW&&!irControl&&!autoWithoutIrConfirmed)return;
    waitIR=mode==AUTO_VIEW&&irControl&&!autoFlameProved(t);
    if(!waitIR)calculate(t,mode==DEMO?testA*10:airValue(),k,true);
  }
  state=waitIR?State::WaitIR:State::Simulating;
  watching=mode==AUTO_VIEW&&!waitIR;
  hasNote=false;began=fanAt=pumpAt=t;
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
    autoHandoff=false;fanAt=pumpAt=t;
    keepTemperatureChecks=true;watching=false;
    stage=0;
  }
  mode=next;
  autoWithoutIrConfirmed=mode==AUTO_VIEW&&!irControl;
  diag::enqueue(diag::Mode);
  return true;
}
// Evaluate current faults once per active cycle, immediately before regulation.
bool checkRunProtection(uint32_t now){
  if(stopPressed()&&running()){stopRun();home();return false;}
  if(!running())return false;
  if(mode==DEMO){
    if(testK>=cutoff){trip(5);return false;}
    return true;
  }

  byte why=waterFault(now);
  bool automatic=mode==AUTO_VIEW;
  bool flame=automatic&&autoFlameProved(now);
  if(!why&&automatic&&watching&&irControl&&!flame)why=3;
  if(!why&&(automatic||keepTemperatureChecks)&&(!validA(now)||!validK(now)))why=4;
  if(why){trip(why);return false;}

  if((enabled[1]&&!cutoff)||
     (automatic&&(!autoSensorsEnabled()||cutoff<=waterTarget||
                 (irControl?!flameConfigured():!autoWithoutIrConfirmed)))){
    stopRun();return false;
  }
  if(keepTemperatureChecks&&!enabled[0]){trip(4);return false;}
  return !waiting()||flame;
}

void advance(uint32_t t){
  if(mode==MAN){
    goalF=manualFanGoal();
    goalP=manualPumpGoal();
  }else{
    int k=mode==DEMO?testK*4:waterValue();
    if(waiting()){
      state=State::Simulating;watching=true;
      fanAt=pumpAt=t;
      calculate(t,airValue(),k,true);
    }
    calculate(t,mode==DEMO?testA*10:airValue(),k,false);
    goalF=level(fminPct,fmaxPct,stage);
    goalP=level(pminPct,pmaxPct,stage);
    if(autoHandoff){
      if(stage==1&&(atTarget||limited)){
        transferFan=min(transferFan,goalF);
        transferPump=min(transferPump,goalP);
      }
      goalF=transferFan;goalP=transferPump;
    }
    if(mode==DEMO){fan=goalF;pump=goalP;return;}
  }

  // Pair transitions favor available air: reduce fuel before reducing air,
  // and establish the new air command before increasing fuel.
  int permittedPump=enabled[1]?goalP:0;
  bool urgentReduction=mode==AUTO_VIEW&&(limited||atTarget);
  bool pumpRising=pump<permittedPump;
  bool fanTurningOff=!goalF&&fan>0;
  if(!pumpRising)rampDuty(pump,permittedPump,pumpAt,t,urgentReduction||fanTurningOff);
  if(!goalF||fan<=goalF||pump<=permittedPump)rampDuty(fan,goalF,fanAt,t,urgentReduction);
  if(pumpRising&&fan>=goalF)rampDuty(pump,permittedPump,pumpAt,t);
}

void applyPowerOutputs(){
  // STOP can arrive between the protection check and the GPIO write.
  if(stopPressed()&&running()){stopRun();home();return;}
  if(alarm||state!=State::Simulating||mode==DEMO){disableOutputs();return;}
  byte appliedFan=boundedDuty(fan,fminPct,fmaxPct);
  byte appliedPump=boundedDuty(pump,pminPct,pmaxPct);
  if(appliedPump<pumpOutput.percent){
    pumpOutput.apply(appliedPump);fanOutput.apply(appliedFan);
  }else{
    fanOutput.apply(appliedFan);pumpOutput.apply(appliedPump);
  }
}
void controlPower(uint32_t now){
  if(checkRunProtection(now))advance(now);
  applyPowerOutputs();
}
#include "Menu.h"
#include "Telemetry.h"
void setup(){
  for(byte p:outs){digitalWrite(p,LOW);pinMode(p,OUTPUT);}
  fanOutput.percent=pumpOutput.percent=0;
  // Runtime faults start empty. The independent interlock is external.
  alarm=0;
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
  state=State::SelfTest;
  wdt_enable(WDTO_1S);
}
void loop(){
  wdt_reset();telemetry::trackLoop(micros());
  if(stopPressed()&&running()){stopRun();home();editing=false;}
  sample(millis(),enabled);
  sampleFlame(millis());uint32_t t=millis();
  stats::tally(t);
  protection(t);controls(t);
  controlPower(millis());stats::sampleState();
  history::service(t);
  if(config::ready())config::service(t);
  diag::service(t);
  telemetry::timing(t);telemetry::service(t);render(t);
}
