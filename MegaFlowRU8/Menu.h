#pragma once
const char* modes[]={"РУЧНОЙ","АВТО РАСЧЕТ","МОДЕЛЬ"};
const byte menuPages[]={TEMPS,REG,PROTECT,GRAPHS,STATS,JOURNAL,DISPLAY_PAGE,SOUND,SERVICE,SYSTEM};
const char* menuNames[]={"ТЕМПЕРАТУРА","РЕГУЛИРОВАНИЕ","ЗАЩИТА","ГРАФИКИ","СТАТИСТИКА","ЖУРНАЛ СОБЫТИЙ","ЭКРАН","ЗВУК","СЕРВИС","СИСТЕМА"};
const char* causes[]={"","ОШИБКА ТЕРМОПАРЫ","ПЕРЕГРЕВ","НЕТ ИК","НЕТ ДАННЫХ ДАТЧИКОВ","МОДЕЛЬ / ПЕРЕГРЕВ","","АРХИВНАЯ БЛОКИРОВКА"};
const char* temperatureLabels[]={"ЦЕЛЬ ВОЗДУХА","ЦЕЛЬ АНТИФРИЗА","КОРР. ВОЗДУХ","КОРР. АНТИФРИЗ"};
const char* regulation[]={"ПРИОРИТЕТ","ГИСТ. ВОЗДУХ","ГИСТ. АНТИФРИЗ","ИНТЕРВАЛ","ПРЕДЕЛЫ","ШЕСТЬ СТУПЕНЕЙ"};
const char* protectionLabels[]={"ОТСЕЧКА","ИК ЦИФ","КОНТРОЛЬ ИК","ДАТЧИКИ","НАСТРОЙКА ИК"};
const char* bounds[]={"ВЕНТ МИН","ВЕНТ МАКС","НАСОС МИН","НАСОС МАКС"};
const char* sensors[]={"ВОЗДУХ","АНТИФРИЗ"};
const char* flameLabels[]={"ПОРОГ ИК","ПОЛЯРНОСТЬ ИК","ГИСТЕРЕЗИС ИК","ВХОД ИК"};
const char* screenLabels[]={"НОЧНОЙ РЕЖИМ","АНИМАЦИИ"};
const char* soundLabels[]={"ЗУММЕР","ЗВУК КНОПОК","ПРОВЕРИТЬ ЗВУК"};
const char* serviceLabels[]={"МОДЕЛЬ ВКЛ / ВЫКЛ","ДАТЧИКИ","ПРОВЕРИТЬ ЗВУК"};
const char* systemLabels[]={"ВЕРСИЯ РУ8.5","ЗАВОДСКОЙ СБРОС"};
int* temperatureSettings[]={&airTarget,&waterTarget,&airTrim,&waterTrim};
int* regSettings[]={&priorityWater,&airBand,&waterBand,&intervalSec};
int* limitSettings[]={&fminPct,&fmaxPct,&pminPct,&pmaxPct};
int* screenSettings[]={&nightMode,&animations};
int* soundSettings[]={&buzzer::buzzerType,&buzzer::keySound};

bool editing=false,modeDialog=false,menuGesture=false;
uint32_t modeAskedAt=0;
constexpr uint32_t modeTimeout=10000UL;
void cancelDialog(){editing=modeDialog=false;edit=-1;}
byte parentPage=MENU,menuCursor=0,parentCursor=0;
uint32_t lastUser=0;
int journalAge=0;
diag::JournalPreview journalPreview;
bool dayStats=false,journalTiming=false;
#include "GraphView.h"

byte itemCount(){
  switch(page){
    case MENU:return sizeof menuPages;
    case REG:return 6;
    case PROTECT:return 5;
    case SOUND:case SERVICE:return 3;
    case SENS:return 2;
    case DISPLAY_PAGE:case SYSTEM:return 2;
    default:return 4;
  }
}
int getValue(byte item){
  switch(page){
    case TEMPS:return *temperatureSettings[item];
    case REG:return *regSettings[item];
    case PROTECT:return item==0?cutoff:item==1?polarity:irControl;
    case FLAME:return item==0?irThreshold:item==1?irBelow:item==2?irHysteresis:analogFlameInput;
    case SENS:return enabled[item];
    case LIMITS:return *limitSettings[item];
    case DISPLAY_PAGE:return *screenSettings[item];
    case SOUND:return *soundSettings[item];
    default:return 0;
  }
}
void changeEdit(int d){
  int lo=0,hi=1,step=1;
  if(!d)return;
  switch(page){
    case TEMPS:
      lo=cursor<2?1:-10;
      hi=cursor==0?50:cursor==1?119:10;
      break;
    case REG:
      lo=cursor?1:0;
      hi=cursor==0?1:cursor==1?airTarget:cursor==2?waterTarget:255;
      break;
    case PROTECT:hi=cursor==0?120:1;break;
    case FLAME:hi=cursor==0?1023:cursor==2?63:1;break;
    case LIMITS:
      step=POWER_STEP;hi=100;
      if(cursor%2)lo=*limitSettings[cursor-1]+MIN_SPAN;
      else hi=*limitSettings[cursor+1]-MIN_SPAN;
      break;
    case SOUND:if(cursor==0)hi=2;break;
  }
  edit=constrain(edit+d*step,lo,hi);
}
void saveEdit(){
  switch(page){
    case TEMPS:
      *temperatureSettings[cursor]=edit;
      airBand=min(airBand,airTarget);waterBand=min(waterBand,waterTarget);
      break;
    case REG:*regSettings[cursor]=edit;break;
    case PROTECT:
      if(cursor==0)cutoff=edit;
      else if(cursor==1){polarity=edit;pinMode(IR,polarity==1?INPUT:INPUT_PULLUP);}
      else{irControl=edit;autoWithoutIrConfirmed=false;}
      resetFlame();
      break;
    case FLAME:
      if(cursor==0)irThreshold=edit;
      else if(cursor==1)irBelow=edit;
      else if(cursor==2)irHysteresis=edit;
      else analogFlameInput=edit;
      resetFlame();
      break;
    case SENS:
      enabled[cursor]=edit;
      if(!edit){
        selectRunMode(MAN,millis());
        if(cursor==1)manualP=0;
      }
      resetFlame();
      break;
    case LIMITS:*limitSettings[cursor]=edit;break;
    case DISPLAY_PAGE:*screenSettings[cursor]=edit;break;
    case SOUND:buzzer::clear();*soundSettings[cursor]=edit;break;
  }
  editing=false;hasNote=false;
}
void openSubpage(byte target){
  parentPage=page;parentCursor=cursor;page=target;cursor=0;
}
void openRoot(){
  page=MENU;cursor=menuCursor;
}
bool pageAction(uint32_t t){
  if(page==REG&&cursor>=4){openSubpage(cursor==4?LIMITS:TABLE);return true;}
  if(page==PROTECT&&cursor==3){openSubpage(SENS);return true;}
  if(page==PROTECT&&cursor==4){openSubpage(FLAME);return true;}
  if(page==SERVICE&&cursor==1){openSubpage(SENS);return true;}
  if((page==SOUND||page==SERVICE)&&cursor==2){buzzer::play(buzzer::Check,t);return true;}
  if(page==SYSTEM&&cursor==0)return true;
  if(running()&&page!=DISPLAY_PAGE&&page!=SOUND){
    info(UI("СНАЧАЛА СТОП"));return true;
  }
  if(page==SERVICE){
    selectRunMode(mode==DEMO?MAN:DEMO,t);home();return true;
  }
  return false;
}
void askMode(int next,uint32_t now){
  edit=next;modeDialog=true;modeAskedAt=now;hasNote=false;
}
void controls(uint32_t t){
  int a=rotation(26,27,0),b=rotation(28,32,1);
  scanKeys(t);
  bool ok=buttons.pressed[OkKey],go=buttons.pressed[StartKey];
  bool first=buttons.pressed[EncoderOne],second=buttons.pressed[EncoderTwo];
  if(buttons.pressed[MenuKey])menuGesture=true;
  bool main=menuGesture&&buttons.stable[MenuKey]&&t-buttons.downAt[MenuKey]>=1000UL;
  bool back=menuGesture&&buttons.released[MenuKey];
  if(main||back)menuGesture=false;
  if(a||b||back||main||ok||go||first||second||buttons.pressed[MenuKey])lastUser=t;
  if(alarm&&ok)buzzer::acknowledge();
  if(!alarm&&(back||main||ok||go||first||second))buzzer::play(buzzer::Key,t);
  if(stopPressed()){if(running())stopRun();home();cancelDialog();return;}
  if(main||(page!=HOME&&t-lastUser>=60000UL)){home();cancelDialog();return;}
  if(modeDialog){
    if(alarm||diag::latchError||back||t-modeAskedAt>=modeTimeout)cancelDialog();
    else if(ok){
      int selected=edit;
      bool confirmRestoredMode=mode==AUTO_VIEW&&selected==mode&&!irControl;
      cancelDialog();
      if(selectRunMode(selected,t,true)&&confirmRestoredMode)info(UI("ПОДТВЕРЖДЕНО / ПУСК"));
    }
    return;
  }
  if(back){
    hasNote=false;
    if(editing)cancelDialog();
    else if(page==HOME)openRoot();
    else if(page==MENU)home();
    else if(page==LIMITS||page==TABLE||page==SENS||page==FLAME){page=parentPage;cursor=parentCursor;}
    else openRoot();
    return;
  }
  if(page==HOME){
    if(alarm||diag::latchError)return;
    if(second){page=GRAPHS;return;}
    if(first&&mode!=DEMO){
      askMode(mode==MAN?AUTO_VIEW:MAN,t);
      return;
    }
    if(mode==MAN){
      if(a&&inheritedFan){manualF=(transferFan+2)/5*5;inheritedFan=false;}
      if(b&&inheritedPump){manualP=(transferPump+2)/5*5;inheritedPump=false;}
      manualF=constrain(manualF+POWER_STEP*a,0,100);
      if(!enabled[1]){manualP=0;if(b)info(UI("НАСОС ЗАБЛОКИРОВАН"));}
      else manualP=constrain(manualP+POWER_STEP*b,0,100);
    }else if(mode==AUTO_VIEW){
      if(a)airTarget=constrain(airTarget+a,1,50);
      if(b&&(!running()||cutoff>1))waterTarget=constrain(waterTarget+b,1,running()?cutoff-1:119);
      airBand=min(airBand,airTarget);waterBand=min(waterBand,waterTarget);
    }else{
      testA=constrain(testA+a,0,50);testK=constrain(testK+b,0,120);
    }
    if(go){
      if(mode==AUTO_VIEW&&!irControl&&!autoWithoutIrConfirmed)askMode(AUTO_VIEW,t);
      else startRun(t);
    }
    return;
  }
  if(page==GRAPHS){
    graphSpan=(graphSpan+4+a)%4;
    graphChannel=(graphChannel+3+b+int(second))%3;
    return;
  }
  bool confirm=second||(ok&&!alarm);
  if(page==JOURNAL)journalPreview.update(journalAge);
  if(page==STATS||page==JOURNAL){
    if(editing&&confirm){
      if(page==STATS)stats::reset();
      else {diag::enqueue(diag::Cleared);journalAge=0;}
      cancelDialog();
    }else if(!editing&&first)editing=true;
    if(!editing){
      if(page==STATS&&a)dayStats=!dayStats;
      if(page==JOURNAL){
        journalAge=constrain(journalAge+a,0,diag::capacity-1);
        if(b)journalTiming=!journalTiming;
      }
    }
    return;
  }
  if(page==TABLE){if(first){page=parentPage;cursor=parentCursor;}return;}
  if(editing){
    if(page==SYSTEM){
      if(confirm){
        config::restoreDefaults();
        pinMode(IR,INPUT_PULLUP);resetFlame();autoWithoutIrConfirmed=false;
        buzzer::clear();cancelDialog();home();
      }
    }else{
      changeEdit(b);
      if(confirm)saveEdit();
    }
    return;
  }
  int count=itemCount();
  cursor=(cursor+count+a)%count;
  if(page==MENU){
    if(first){menuCursor=cursor;page=menuPages[cursor];cursor=0;}
  }else if(first){
    if(pageAction(t))return;
    if(page==SYSTEM){editing=true;return;}
    edit=getValue(cursor);editing=true;
  }
}
void faultTemperature(char* out,size_t length,const char* label,int value){
  if(value==INT16_MIN)format(out,length,UI("%s / НЕТ ДАННЫХ"),label);
  else format(out,length,UI("%s %s%d.%02d °С"),label,value<0?"-":"",
              abs(value)/4,abs(value)%4*25);
}
const char* maxFaultText(byte detail){
  switch(detail>>3){
    case 1:return "МАКС6675 / НЕТ ДАННЫХ";
    case 2:return "МАКС6675 / ОБРЫВ";
    case 3:return "МАКС6675 / КАДР";
    case 4:return "МАКС6675 / НОЛЬ";
    default:return "ДАТЧИК / МАКС6675";
  }
}
void renderFault(char* out,size_t length,byte row,const char* currentWater){
  const auto& fault=diag::fault;
  if(row==0){strcpy(out,alarm?causes[alarm]:"СИСТЕМА / ПАМЯТЬ");return;}
  if(row==7){copyText(out,diag::clearing?UI("СБРОС / ЗАПИСЬ"):UI("СБРОС / СТОП НА 2 С"));return;}
  if(row==6&&diag::latchError){copyText(out,UI("ПАМЯТЬ / ПУСК ЗАПРЕЩЕН"));return;}
  if(alarm==2||alarm==5){
    if(row==1)copyText(out,alarm==2?UI("ДАТЧИК / АНТИФРИЗ"):UI("ДАТЧИК / МОДЕЛЬ"));
    if(row==2)faultTemperature(out,length,"СРАБОТАЛО",fault.water);
    if(row==3)faultTemperature(out,length,"ПОРОГ",fault.limit?fault.limit*4:INT16_MIN);
    if(row==4&&fault.limit&&fault.water!=INT16_MIN)faultTemperature(out,length,"ПРЕВЫШ.",fault.water-fault.limit*4);
    if(row==5){
      if(alarm==5)faultTemperature(out,length,"СЕЙЧАС",testK*4);
      else faultTemperature(out,length,"СЕЙЧАС",validK(millis())?cutoffWater():INT16_MIN);
    }
  }else if(alarm==3&&diag::isAnalogFault(fault.detail)){
    if(row==1){
      if(fault.detail&diag::analogFaultStale)copyText(out,UI("ИК / НЕТ СВЕЖИХ ДАННЫХ"));
      else format(out,length,UI("ИК АН ПРИ АВАРИИ %d"),fault.air);
    }
    if(row==2)format(out,length,UI("ПОРОГ ИК %d"),fault.water);
    if(row==3)copyText(out,fault.detail&diag::analogFaultBelow?UI("ПЛАМЯ НИЖЕ ПОРОГА"):UI("ПЛАМЯ ВЫШЕ ПОРОГА"));
    if(row==5&&freshIR(millis()))format(out,length,UI("ИК АН СЕЙЧАС %d"),irRaw);
  }else if(alarm==3){
    if(row==1&&(fault.detail&32))format(out,length,UI("ИК / УРОВЕНЬ %d"),(fault.detail>>3)&1);
    if(row==2&&(fault.detail&32))format(out,length,UI("ИК / ОЖИДАЛСЯ %d"),(fault.detail>>4)&1);
    if(row==5)format(out,length,UI("ИК СЕЙЧАС %d"),irLevel);
  }else if(alarm==1||alarm==4){
    if(row==1)strcpy(out,alarm==1?maxFaultText(fault.detail):"ДАТЧИКИ / АВТО");
    if(row==2)format(out,length,UI("ВОЗДУХ / %s"),fault.air==INT16_MIN?"НЕТ ДАННЫХ":"ДАННЫЕ ЕСТЬ");
    if(row==3)faultTemperature(out,length,"АНТИФРИЗ",fault.water);
    if(row==5)format(out,length,UI("СЕЙЧАС %s"),currentWater);
  }
  if(row==6&&alarm)copyText(out,valveCloseRequested()?UI("Д39 / КОМАНДА ЗАКР."):UI("Д39 / КОМАНДА ОТКР."));
}
#include "Dashboard.h"
void render(uint32_t t){
  static byte row=0,prev=255;
  static uint32_t last=0;
  if(hasNote&&int32_t(t-noteAt)>=2200)hasNote=false;
  bool painted=false;
#if PANEL
  if(prev!=page&&(prev==GRAPHS||page==GRAPHS))dash::lastScreen=255;
  painted=dash::active(t);
  if(page==GRAPHS&&!painted)plot::draw();
  if(!painted)lcd::flush();
  if(page!=GRAPHS||painted)plot::shown=false;
#endif
  if(prev!=page){row=0;prev=page;}
  if(t-last<17)return;
  last=t;
  char s[90]={},a[16],k[18];uint16_t color=0xffff;
  if(!enabled[0])copyText(a,UI("ВЫКЛ"));
  else if(!validA(t))copyText(a,UI("ОШИБКА"));
  else format(a,sizeof a,UI("%s%d.%d °С"),airValue()<0?"-":"",abs(airValue())/10,abs(airValue())%10);
  if(!enabled[1])copyText(k,UI("ВЫКЛ"));
  else if(!validK(t))copyText(k,UI("ОШИБКА"));
  else format(k,sizeof k,UI("%s%d.%02d °С"),waterValue()<0?"-":"",abs(waterValue())/4,abs(waterValue())%4*25);
  if(row==0)color=0x07ff;
  if(row==7)color=0xfd20;
  if(page==HOME&&modeDialog){
    if(row==0)copyText(s,edit==AUTO_VIEW&&!irControl?UI("ПЕРЕЙТИ В АВТО БЕЗ ИК?"):UI("СМЕНА РЕЖИМА"));
    if(row==2)strcpy(s,modes[edit]);
    if(row==4)format(s,sizeof s,UI("ОСТАЛОСЬ %lu С"),(unsigned long)((modeTimeout-(t-modeAskedAt)+999UL)/1000UL));
    if(row==7)copyText(s,UI("ОК / МЕНЮ ОТМЕНА"));
  }else if(page==HOME&&(alarm||diag::latchError)){
    renderFault(s,sizeof s,row,k);
    if(!row)color=0xf800;
  }else if(row==7&&hasNote)copyText(s,note);
  else if(page==HOME){
    if(mode==DEMO){format(a,sizeof a,UI("%d °С"),testA);format(k,sizeof k,UI("%d °С"),testK);}
    switch(row){
      case 0:if(waiting())copyText(s,UI("АВТО / ЖДУ ИК"));
        else format(s,sizeof s,UI("%s / %s"),modes[mode],running()?(mode==DEMO?"ИМИТАЦИЯ":"КОМАНДЫ"):"СТОП");break;
      case 1:format(s,sizeof s,UI("ВОЗДУХ %s / %d"),a,airTarget);break;
      case 2:format(s,sizeof s,UI("АНТИФРИЗ %s / %d"),k,waterTarget);break;
      case 3:format(s,sizeof s,UI("ВЕНТИЛЯТОР %3d%% / %3d%%"),shownFan(),mode==MAN?manualFanGoal():goalF);color=0x07ff;break;
      case 4:format(s,sizeof s,UI("НАСОС %3d%% / %3d%%"),shownPump(),mode==MAN?manualPumpGoal():goalP);color=0xfd20;break;
      case 5:if(mode==DEMO)format(s,sizeof s,UI("СТУПЕНЬ %d / 6"),stage);
        else if(mode==AUTO_VIEW)format(s,sizeof s,UI("СТУП. %d / %s"),stage,irControl?"КОНТРОЛЬ ИК":"БЕЗ ИК");
        else copyText(s,UI("ИК ВНЕ РУЧНОГО РЕЖИМА"));break;
      case 6:if(mode==DEMO)copyText(s,UI("ТОЛЬКО РАСЧЕТ"));
        else if(!enabled[1])copyText(s,UI("ТОЛЬКО ВЕНТИЛЯТОР"));
        else if(!cutoff)copyText(s,UI("ЗАЩИТА НЕ НАСТРОЕНА"));
        else format(s,sizeof s,UI("ОТСЕЧКА %d °С"),cutoff);break;
      default:if(config::blocked())copyText(s,UI("ПАМЯТЬ / ПУСК ЗАПРЕЩЕН"));
        else if(config::failed||diag::journalError||stats::memoryError)copyText(s,UI("СИСТЕМА / ПАМЯТЬ"));
        else if(diag::waterBad)copyText(s,UI("ОШИБКА АНТИФРИЗА"));
        else if(diag::airBad)copyText(s,UI("ПРОВЕРЬТЕ ДАТЧИК ВОЗДУХА"));
        else if(config::dirty||config::step)copyText(s,UI("ОЖИДАНИЕ ЗАПИСИ"));
        else if(running())copyText(s,mode==DEMO?UI("ВЫХОДЫ ВЫКЛ"):UI("ШИМ / БЕЗ ОБР. СВЯЗИ"));
        else copyText(s,UI("МЕНЮ / КНОПКА 38"));
    }
  }else if(page==GRAPHS){
    const char* spans[]={"15 МИН","1 Ч","6 Ч","24 Ч"};
    const char* channels[]={"ВОЗДУХ","АНТИФРИЗ","СТУПЕНЬ"};
    if(row==0)format(s,sizeof s,UI("%s / %s"),channels[graphChannel],spans[graphSpan]);
#if PANEL
    if(row==1)format(s,sizeof s,UI("ШКАЛА %d / %d"),graphLow-(graphChannel==2?0:20),graphHigh-(graphChannel==2?0:20));
#else
    if(row>0&&row<7){
      byte value=history::get(graphSpan,row-1,graphChannel);
      if(value!=history::missing)format(s,sizeof s,UI("ТОЧКА %u / %d"),row,value-(graphChannel==2?0:20));
    }
#endif
    if(row==7)copyText(s,UI("ЭНК. 1 / 2 / МЕНЮ"));
  }else if(page==STATS){
    stats::Record totals=dayStats?stats::lastDay():stats::counts;
    if(row==0)strcpy(s,dayStats?"ПОСЛЕДНИЕ 24 Ч":"СТАТИСТИКА / ВСЕ");
    if(row==1)format(s,sizeof s,UI("КОНТРОЛЛЕР %lu С"),(unsigned long)(totals.total-totals.resetAt));
    if(row==2)format(s,sizeof s,UI("РУЧН. И АВТО %lu С"),(unsigned long)totals.virtualRun);
    if(row==3)format(s,sizeof s,UI("МОДЕЛЬ %lu С"),(unsigned long)totals.modelRun);
    if(row==4){
      if(totals.confirmed)format(s,sizeof s,UI("АРХИВ ПОДТВ. %lu С"),(unsigned long)totals.confirmed);
      else copyText(s,UI("ОБОРУД. НЕТ ДАННЫХ"));
    }
    if(row==5)format(s,sizeof s,UI("П %lu / С %lu / А %lu"),(unsigned long)totals.starts,(unsigned long)totals.stops,(unsigned long)totals.faults);
    if(row==6)format(s,sizeof s,UI("СЕАНС %lu С"),(unsigned long)(running()?stats::session:0));
    if(row==7)strcpy(s,editing?"ОК / СБРОСИТЬ":"ОК / СБРОС");
  }else if(page==JOURNAL){
    const diag::Entry& entry=journalPreview.entry;
    bool found=journalPreview.found&&journalPreview.age==journalAge;
    if(row==0)copyText(s,UI("ЖУРНАЛ СОБЫТИЙ"));
    else if(row==7)strcpy(s,editing?"ОК / УДАЛИТЬ ЖУРНАЛ":"ОК / ОЧИСТИТЬ");
    else if(row==1){
      byte why=diag::reason(entry.detail);
      strcpy(s,found?(entry.code==diag::Fault&&why!=6?causes[why]:diag::eventText(entry.code)):
             journalPreview.pending?"ЧТЕНИЕ ЖУРНАЛА":"НЕТ ЗАПИСИ");
    }
    else if(found){
      bool faultData=entry.code==diag::Fault&&(entry.mode&diag::faultFormat);
      byte why=diag::reason(entry.detail),recordMode=faultData?entry.mode&3:entry.mode;
      byte recordStage=faultData?(entry.mode>>2)&7:entry.stage;
      if(row==2)format(s,sizeof s,UI("%lu / КОД %u"),(unsigned long)entry.seq,faultData?why:entry.detail);
      if(row==3)format(s,sizeof s,UI("ОБЩАЯ %lu С"),(unsigned long)entry.total);
      if(row==4)format(s,sizeof s,UI("ОТ ПУСКА %lu С"),(unsigned long)entry.uptime);
      if(row==5){
        char air[10],water[10];
        if(entry.air==INT16_MIN)copyText(air,UI("--"));else format(air,sizeof air,UI("%d"),entry.air);
        if(entry.water==INT16_MIN)copyText(water,UI("--"));else format(water,sizeof water,UI("%d"),entry.water);
        if(!faultData||!diag::isAnalogFault(entry.detail))format(s,sizeof s,UI("А10 %s / К4 %s"),air,water);
      }
      if(row==6)format(s,sizeof s,UI("%s / %u"),recordMode<=DEMO?modes[recordMode]:"--",recordStage);
      if(faultData&&!journalTiming&&(why==2||why==5)){
        if(row==3)faultTemperature(s,sizeof s,"СРАБОТАЛО",entry.water);
        if(row==4)faultTemperature(s,sizeof s,"ПОРОГ",entry.stage*4);
        if(row==5)faultTemperature(s,sizeof s,"ПРЕВЫШ.",entry.water==INT16_MIN?INT16_MIN:entry.water-entry.stage*4);
      }else if(faultData&&!journalTiming&&why==1&&row==5){
        strcpy(s,maxFaultText(entry.detail));
      }else if(faultData&&!journalTiming&&why==3&&row==5){
        if(diag::isAnalogFault(entry.detail)){
          if(entry.detail&diag::analogFaultStale)format(s,sizeof s,UI("ИК НЕТ ДАННЫХ / %d"),entry.water);
          else format(s,sizeof s,UI("ИК АН %d / ПОРОГ %d"),entry.air,entry.water);
        }else format(s,sizeof s,UI("ИК %u / ОЖИДАЛСЯ %u"),(entry.detail>>3)&1,(entry.detail>>4)&1);
      }
    }
  }else if(page==MENU){
    if(!row)copyText(s,UI("НАСТРОЙКИ"));
    else{
      int item=constrain(int(cursor)-3,0,3)+row-1;
      strcpy(s,menuNames[item]);if(cursor==item)color=0x07e0;
    }
  }else if(page==TABLE){
    if(!row)copyText(s,UI("СТУПЕНЬ / ВЕНТ / НАСОС"));
    else if(row<7)format(s,sizeof s,UI("%u    %3d%%    %3d%%"),row,level(fminPct,fmaxPct,row),level(pminPct,pmaxPct,row));
  }else{
    const char* const* labels=page==TEMPS?temperatureLabels:page==REG?regulation:page==PROTECT?protectionLabels:
      page==LIMITS?bounds:page==SENS?sensors:page==FLAME?flameLabels:page==DISPLAY_PAGE?screenLabels:page==SOUND?soundLabels:
      page==SERVICE?serviceLabels:systemLabels;
    if(!row){
      if(page==LIMITS)copyText(s,UI("ПРЕДЕЛЫ"));
      else if(page==SENS)copyText(s,UI("ДАТЧИКИ"));
      else if(page==FLAME)copyText(s,UI("НАСТРОЙКА ИК"));
      else strcpy(s,menuNames[menuCursor]);
    }else if(row==7){
      if(page==SYSTEM&&editing)copyText(s,UI("ОК / СБРОСИТЬ"));
      else if(hasNote)copyText(s,note);
      else copyText(s,editing?UI("ЭНК. 2 / ПРИМЕНИТЬ"):UI("ЭНК. 1 / ВЫБОР"));
    }else if(row<=itemCount()){
      byte i=row-1;
      bool selected=cursor==i;
      if(selected)color=editing?0xfd20:0x07e0;
      bool value=page==TEMPS||page==LIMITS||page==SENS||page==FLAME||(page==REG&&i<4)||
        (page==PROTECT&&i<3)||((page==DISPLAY_PAGE||page==SOUND)&&i<2);
      int v=0;
      if(value)v=selected&&editing?edit:getValue(i);
      if(!value)strcpy(s,labels[i]);
      else if(page==REG&&i==0)format(s,sizeof s,UI("%s / %s"),labels[i],v?"АНТИФРИЗ":"ВОЗДУХ");
      else if(page==SOUND&&i==0)copyText(s,v==1?UI("ЗУММЕР / АКТИВНЫЙ"):v==2?UI("ЗУММЕР / ПАССИВНЫЙ"):UI("ЗУММЕР / ВЫКЛ"));
      else if(page==PROTECT&&i==2)copyText(s,v?UI("КОНТРОЛЬ ИК / ВКЛ"):UI("КОНТРОЛЬ ИК / ВЫКЛ"));
      else if(page==FLAME&&i==1)copyText(s,v?UI("ПЛАМЯ НИЖЕ ПОРОГА"):UI("ПЛАМЯ ВЫШЕ ПОРОГА"));
      else if(page==FLAME&&i==3)copyText(s,v?UI("ИК ВХОД / АНАЛОГ"):UI("ИК ВХОД / ЦИФРА"));
      else if(page==PROTECT&&(i==0?v==0:v<0))format(s,sizeof s,UI("%s / НЕ ЗАДАНО"),labels[i]);
      else format(s,sizeof s,UI("%s / %d"),labels[i],v);
    }
    if(page==FLAME&&row==5){
      if(freshIR(t))format(s,sizeof s,UI("ИК АН %d / ЦИФ %d"),irRaw,irLevel);
      else copyText(s,UI("ИК / НЕТ ДАННЫХ"));
    }
    if(page==FLAME&&row==6&&freshIR(t))copyText(s,analogSignal?UI("ПЛАМЯ"):UI("НЕТ ПЛАМЕНИ"));
    if(page==SERVICE&&row==4)copyText(s,UI("АВТОМАТИКА АВТОНОМНА"));
    if(page==SENS&&row>=4&&row<=6){
      if(row==4)format(s,sizeof s,UI("ВОЗДУХ %s"),a);
      if(row==5)format(s,sizeof s,UI("АНТИФРИЗ %s"),k);
      if(row==6)format(s,sizeof s,UI("ИК АН %d / ЦИФ %d"),irRaw,irLevel);
    }
  }
  if(Serial.availableForWrite()>int(strlen(s))+2)Serial.println(s);
  if(!painted&&(page!=GRAPHS||row<2||row==7))lcd::update(row,s,color);
  row=(row+1)%8;
}
