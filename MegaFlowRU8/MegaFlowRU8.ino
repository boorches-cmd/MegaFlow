// Mega 2560. RU8.0. Только надзор и имитация. Все силовые выходы LOW.
#include <Arduino.h>
#include <avr/wdt.h>
#include "ResetCause.h"
#include "Panel.h"
#include "Sensors.h"
#include "Drivers.h"
#include "Text.h"
int nightMode=0;
#include "Buzzer.h"
#include "External.h"
int airTrim=0,waterTrim=0,animations=1;
int airTarget=22,waterTarget=60,cutoff=0,polarity=-1;
int fminPct=10,fmaxPct=90,pminPct=10,pmaxPct=90;
#include "Stages.h"
bool enabled[3]={true,true,true};
const byte HOME=0, MENU=1, TEMPS=2, LIMITS=3, SENS=4, TABLE=5, REG=6, SERVICE=7, JOURNAL=8, GRAPHS=9, STATS=10, PROTECT=11, DISPLAY_PAGE=12, SOUND=13, SYSTEM=14;
const byte MAN=0,AUTO_VIEW=1,DEMO=2;
byte mode=MAN,page=HOME,cursor=0,alarm=0;
int edit=-1,manualF=0,manualP=0,fan=0,pump=0,goalF=0,goalP=0;
int testA=18,testK=45;
bool rampDone=false;
enum class State : byte { SelfTest, Standby, WaitIR, Simulating, Fault };
State state=State::SelfTest;
bool running(){return state==State::WaitIR || state==State::Simulating;}
bool waiting(){return state==State::WaitIR;}
bool watching=false,preview=false,keepIR=false;
bool inheritedFan=false,inheritedPump=false;
int transferFan=0,transferPump=0;
int manualFanGoal(){return inheritedFan?transferFan:manualF;}
int manualPumpGoal(){return inheritedPump?transferPump:manualP;}
bool dark=false,light=false,proved=false;
bool resetReady=false,resetting=false;
uint32_t litAt,resetAt,began,fanAt,pumpAt;
#ifndef ENC1_BUTTON
#define ENC1_BUTTON -1
#endif
#ifndef ENC2_GRAPHS
#define ENC2_GRAPHS 1
#endif
static_assert(ENC1_BUTTON==-1 || ENC1_BUTTON==43,"D43 is an unconfirmed input");
const byte keys[]={38,40,41,42,30,43,29};
bool keyAvailable(byte i){return i<5 || (i==5?ENC1_BUTTON>=0:ENC2_GRAPHS);}
bool stopPressed(){return !digitalRead(31)||(!ENC2_GRAPHS&&!digitalRead(29));}
const byte outs[]={39,22,23,24,25,5,6,7,8};
const char* note="";
uint32_t noteAt;
bool hasNote=false;
void info(const char* x){note=x;noteAt=millis();hasNote=true;}
#include "Settings.h"
int airValue(){return air10+10*airTrim;}
int waterValue(){return coolant4+4*waterTrim;}
bool validK(uint32_t t){return kRead&&coolant4>0&&t-lastK<800UL;}
bool validA(uint32_t t){return air10>=0&&t-lastAir<3500UL;}
bool critical(){return enabled[1]&&enabled[2];}
#include "Diagnostics.h"
#include "Statistics.h"
#include "History.h"
void home(){page=HOME;cursor=0;edit=-1;hasNote=false;}
void stopRun(){
  if(running()){
    stats::record(diag::Stop);
    diag::enqueue(diag::Stop);
    buzzer::play(buzzer::Stop,millis());
  }
  watching=preview=keepIR=false;
  inheritedFan=inheritedPump=autoHandoff=false;
  state=alarm?State::Fault:State::Standby;
  fan=pump=goalF=goalP=stage=0;
}
void trip(byte why){
  stats::record(diag::Fault);
  diag::enqueue(diag::Fault,why);
  alarm=why;stopRun();home();manualP=0;
  if(!diag::persistAlarm(why,byte(cutoff)))alarm=6;
  buzzer::clear();buzzer::play(buzzer::Fault,millis());
  resetReady=resetting=false;
}
void protection(uint32_t t){
  bool signal=polarity>=0&&irLevel==polarity;
  if(!signal){dark=polarity>=0;light=proved=false;}
  else if(dark){
    if(!light){litAt=t;light=true;}
    proved=t-litAt>=500UL;
  }
  if(!alarm&&external::inhibits(t)){
    diag::enqueue(diag::External,byte(external::status(t)));
    trip(7);
  }
  if(running() && mode!=DEMO){
    if(enabled[1] && cutoff && !validK(t))trip(1);
    else if(enabled[1] && cutoff && max(coolant4,waterValue())>=4*cutoff)trip(2);
    else if(watching && !proved)trip(3);
    else if((mode==AUTO_VIEW||keepIR)&&(!validA(t)||!validK(t)))trip(4);
    else if(proved && (mode==AUTO_VIEW || manualPumpGoal()>0) && critical() && cutoff)watching=true;
  }
  if(!alarm)return;
  bool clear=digitalRead(30)&&(ENC2_GRAPHS||digitalRead(29));
  int limit=diag::faultLimit?diag::faultLimit:cutoff;
  if(alarm==6)clear=false;
  else if(alarm==7)clear=clear&&external::status(t)==external::Status::Permitted;
  else if(alarm==5)clear=clear && testK<limit;
  else if(alarm==4)clear=clear && validA(t) && validK(t) && max(coolant4,waterValue())<4*limit && !signal;
  else clear=clear&&(!enabled[1]||(validK(t)&&max(coolant4,waterValue())<4*limit))&&!signal;
  if(!clear){resetReady=resetting=false;return;}
  if(digitalRead(31)){resetReady=true;resetting=false;return;}
  if(!resetReady)return;
  if(!resetting){resetting=true;resetAt=t;}
  if(t-resetAt>=2000){
    if(!diag::persistAlarm(0,0)){alarm=6;return;}
    diag::enqueue(diag::Reset,alarm);
    alarm=0;stopRun();home();
    buzzer::clear();buzzer::play(buzzer::Reset,t);
  }
}
// Событие только после отпускания и нового нажатия. Зажатая при сбросе кнопка игнорируется.
bool keyEvent(byte i,uint32_t t){
  static bool raw[7]={},armed[7]={},repeatArmed[2]={};
  static uint32_t at[7]={},repeatAt[2]={};
  if(!keyAvailable(i))return false;
  bool down=!digitalRead(keys[i]);
  if(i==4 && (alarm||page!=HOME||stopPressed())){
    armed[i]=false;raw[i]=down;at[i]=t;return false;
  }
  if(raw[i]!=down){raw[i]=down;at[i]=t;}
  if(t-at[i]<30)return false;
  if(!down){armed[i]=true;if(i==1||i==2)repeatArmed[i-1]=false;return false;}
  bool repeat=(i==1||i==2)&&page!=HOME&&!alarm;
  if(!armed[i]){
    if(!repeat||!repeatArmed[i-1]||int32_t(t-repeatAt[i-1])<150)return false;
    repeatAt[i-1]=t;return true;
  }
  armed[i]=false;
  if(repeat){repeatAt[i-1]=t+300UL;repeatArmed[i-1]=true;}
  return true;
}
void startRun(uint32_t t){
  if(state!=State::Standby||page!=HOME||stopPressed()||external::inhibits(t))return;
  bool waitIR=false;
  if(mode==MAN){
    if(!critical()&&!manualF){info(UI("НАСОС ЗАБЛОКИРОВАН"));return;}
    if(!manualF&&!manualP){info(UI("ЗАДАЙТЕ ПРОЦЕНТЫ"));return;}
    if(enabled[1] && !cutoff){info(UI("ЗАДАЙТЕ ОТСЕЧКУ"));return;}
    if(enabled[1] && !validK(t)){trip(1);return;}
    if(enabled[1] && max(coolant4,waterValue())>=4*cutoff){trip(2);return;}
    if(critical() && manualP){
      if(!cutoff||polarity<0){info(UI("ЗАДАЙТЕ ЗАЩИТУ"));return;}
      // Вид пуска фиксируется до СТОП. Сигнал не включает насос сам.
      preview=!proved;
    }
  }else{
    if(!cutoff||cutoff<=waterTarget){info(UI("ПРОВЕРЬТЕ ОТСЕЧКУ"));return;}
    if(mode==AUTO_VIEW&&polarity<0){info(UI("ЗАДАЙТЕ ПОЛЯРНОСТЬ"));return;}
    if(mode==AUTO_VIEW&&(!validA(t)||!validK(t)||!enabled[0]||!critical())){
      info(UI("ПРОВЕРЬТЕ ДАТЧИКИ"));return;
    }
    int k=mode==DEMO?testK*4:waterValue();
    if(k>=4*cutoff){trip(mode==DEMO?5:2);return;}
    waitIR=mode==AUTO_VIEW&&!proved;
    if(!waitIR)calculate(t,mode==DEMO?testA*10:airValue(),k,true);
  }
  state=waitIR?State::WaitIR:State::Simulating;
  watching=(mode==AUTO_VIEW || (mode==MAN && manualP>0)) && proved && critical() && cutoff;
  rampDone=false;hasNote=false;began=fanAt=pumpAt=t;
  if(mode==MAN&&manualP&&critical())pump=60;
  stats::record(diag::Start);
  diag::enqueue(diag::Start);
  buzzer::play(buzzer::Start,t);
}
bool selectRunMode(int next,uint32_t t){
  if(next==mode)return true;
  if(!running()){mode=next;diag::enqueue(diag::Mode);return true;}
  if(waiting() || mode==DEMO || next==DEMO){
    info(UI("СНАЧАЛА СТОП"));return false;
  }
  if(next==AUTO_VIEW){
    if(!enabled[0]||!critical()||!validA(t)||!validK(t)||
       cutoff<=waterTarget||!proved||polarity<0){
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
    keepIR=watching;
    stage=0;
  }
  mode=next;
  diag::enqueue(diag::Mode);
  return true;
}
void advance(uint32_t t){
  if(!running())return;
  if(mode!=MAN){
    if(mode==AUTO_VIEW&&polarity<0){info(UI("ЗАДАЙТЕ ПОЛЯРНОСТЬ"));return;}
    int k=mode==DEMO?testK*4:waterValue();
    if(k>=cutoff*4){trip(mode==DEMO?5:2);return;}
    if(waiting()){
      if(!proved)return;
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
  if(!critical())goalP=0;
  if(!goalP){
    pump=0;watching=keepIR;preview=false;
  }else if(!rampDone && t-began<=2000UL){
    uint32_t u=t-began;
    pump=(60UL*(2000-u)+goalP*u+1000)/2000;
  }else if(t-pumpAt>=80){
    rampDone=true;pumpAt=t;pump+=constrain(goalP-pump,-2,2);
  }
  if(!goalF)fan=0;
  else if(t-fanAt>=80){fanAt=t;fan+=constrain(goalF-fan,-2,2);}
  if(!goalF&&!goalP&&!(inheritedFan&&inheritedPump))stopRun();
}
#include "Menu.h"
#include "Telemetry.h"
void setup(){
  for(byte p:outs){digitalWrite(p,LOW);pinMode(p,OUTPUT);}
  for(byte i=0;i<sizeof keys;i++)if(keyAvailable(i))pinMode(keys[i],INPUT_PULLUP);
  for(byte p=26;p<=32;p++)pinMode(p,INPUT_PULLUP);
  Serial.begin(115200);sensorsBegin();lcd::init();
  config::load();
  pinMode(IR,polarity==1?INPUT:INPUT_PULLUP);
  external::begin();
  stats::begin(millis());history::begin(millis());
  diag::load();
  stopRun();
  wdt_enable(WDTO_1S);
}
void loop(){
  wdt_reset();telemetry::trackLoop(micros());sample(millis(),enabled);uint32_t t=millis();
  stats::tally(t);
  protection(t);controls(t);
  // Recheck after UI processing before advancing the virtual request.
  if(stopPressed()&&running()){stopRun();home();editing=false;}
  advance(t);stats::sampleState();
  history::service(t);
  static bool storageTurn=false;
  storageTurn=!storageTurn;
  if(storageTurn&&storage::ready())config::service(t);
  diag::service(t);stats::service();
  if(!storageTurn&&storage::ready())config::service(t);
  telemetry::timing(t);telemetry::service(t);render(t);
}
