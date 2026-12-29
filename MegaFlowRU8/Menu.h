#pragma once
const char* modes[]={"РУЧНОЙ","АВТО РАСЧЕТ","МОДЕЛЬ"};
const byte menuPages[]={TEMPS,REG,PROTECT,GRAPHS,STATS,JOURNAL,DISPLAY_PAGE,SOUND,SERVICE,SYSTEM};
const char* menuNames[]={"ТЕМПЕРАТУРА","РЕГУЛИРОВАНИЕ","ЗАЩИТА","ГРАФИКИ","СТАТИСТИКА","ЖУРНАЛ СОБЫТИЙ","ЭКРАН","ЗВУК","СЕРВИС","СИСТЕМА"};
const char* causes[]={"","ОШИБКА ТЕРМОПАРЫ","ПЕРЕГРЕВ","НЕТ ИК","НЕТ ДАННЫХ ДАТЧИКОВ","МОДЕЛЬ / ПЕРЕГРЕВ","ПАМЯТЬ АВАРИЙ","АРХИВНАЯ БЛОКИРОВКА"};
const char* temperatureLabels[]={"ЦЕЛЬ ВОЗДУХА","ЦЕЛЬ АНТИФРИЗА","КОРР. ВОЗДУХ","КОРР. АНТИФРИЗ"};
const char* regulation[]={"ПРИОРИТЕТ","ГИСТ. ВОЗДУХ","ГИСТ. АНТИФРИЗ","ИНТЕРВАЛ","ПРЕДЕЛЫ","ШЕСТЬ СТУПЕНЕЙ"};
const char* protectionLabels[]={"ОТСЕЧКА","ИК ЦИФ","ДАТЧИКИ"};
const char* bounds[]={"ВЕНТ МИН","ВЕНТ МАКС","НАСОС МИН","НАСОС МАКС"};
const char* sensors[]={"ВОЗДУХ","АНТИФРИЗ","ИК"};
const char* screenLabels[]={"НОЧНОЙ РЕЖИМ","АНИМАЦИИ"};
const char* soundLabels[]={"ЗУММЕР","ЗВУК КНОПОК","ПРОВЕРИТЬ ЗВУК"};
const char* serviceLabels[]={"МОДЕЛЬ ВКЛ / ВЫКЛ","ДАТЧИКИ","ПРОВЕРИТЬ ЗВУК"};
const char* systemLabels[]={"ВЕРСИЯ РУ8.3 К2","ЗАВОДСКОЙ СБРОС"};
int* temperatureSettings[]={&airTarget,&waterTarget,&airTrim,&waterTrim};
int* regSettings[]={&priorityWater,&airBand,&waterBand,&intervalSec};
int* limitSettings[]={&fminPct,&fmaxPct,&pminPct,&pmaxPct};
int* screenSettings[]={&nightMode,&animations};
int* soundSettings[]={&buzzer::buzzerType,&buzzer::keySound};

bool editing=false;
byte parentPage=MENU,menuCursor=0,parentCursor=0;
uint32_t lastUser=0;
int journalAge=0;
diag::JournalPreview journalPreview;
bool dayStats=false;
#include "GraphView.h"

byte itemCount(){
  switch(page){
    case MENU:return sizeof menuPages;
    case REG:return 6;
    case PROTECT:case SENS:case SOUND:case SERVICE:return 3;
    case DISPLAY_PAGE:case SYSTEM:return 2;
    default:return 4;
  }
}
int getValue(byte item){
  switch(page){
    case TEMPS:return *temperatureSettings[item];
    case REG:return *regSettings[item];
    case PROTECT:return item==0?cutoff:polarity;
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
      else{polarity=edit;pinMode(IR,polarity==1?INPUT:INPUT_PULLUP);}
      dark=proved=light=false;
      break;
    case SENS:
      enabled[cursor]=edit;
      if(!edit&&(cursor!=2||mode!=MAN)){selectRunMode(MAN,millis());manualF=manualP=0;}
      dark=proved=light=false;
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
  if(page==PROTECT&&cursor==2){openSubpage(SENS);return true;}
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
void controls(uint32_t t){
  int a=rotation(26,27,0),b=rotation(28,32,1);
  bool back=keyEvent(0,t),up=keyEvent(1,t),down=keyEvent(2,t),ok=keyEvent(3,t),go=keyEvent(4,t);
  bool swap=keyEvent(5,t),graphs=keyEvent(6,t);
  if(a||b||back||up||down||ok||go||swap||graphs)lastUser=t;
  if(alarm&&ok)buzzer::acknowledge();
  if(!alarm&&(back||up||down||ok||go||swap||graphs))buzzer::play(buzzer::Key,t);
  if(stopPressed()){stopRun();home();editing=false;return;}
  // Allow cutoff correction while the fault latch and D39 command remain intact.
  // No sensor toggles, mode changes, factory reset or START on this path.
  if(alarm){
    stopRun();
    if(page==HOME&&alarm==5)testK=constrain(testK+b,0,120);
    if(page!=HOME&&t-lastUser>=60000UL){home();editing=false;return;}
    if(back){
      if(page==HOME){page=PROTECT;menuCursor=2;cursor=0;editing=false;}
      else if(editing){editing=false;edit=-1;}
      else home();
      return;
    }
    if(page==PROTECT&&cursor==0){
      if(editing){
        changeEdit(a+b+int(up)-int(down));
        if(ok)saveEdit();
      }else if(ok){edit=cutoff;editing=true;}
      return;
    }
    if(page!=HOME){home();editing=false;}
    return;
  }
  if(page!=HOME&&t-lastUser>=60000UL){home();editing=false;return;}
  if(back){
    hasNote=false;
    if(editing){editing=false;return;}
    if(page==HOME)openRoot();
    else if(page==MENU)home();
    else if(page==LIMITS||page==TABLE||page==SENS){page=parentPage;cursor=parentCursor;}
    else openRoot();
    return;
  }
  if(page==HOME){
    if(editing){
      if(!hasNote){editing=false;return;}
      if(ok||swap){
        if(selectRunMode(edit,t))hasNote=false;
        editing=false;
      }
      return;
    }
    if(graphs){page=GRAPHS;return;}
    if((ok||swap)&&mode!=DEMO){
      edit=mode==MAN?AUTO_VIEW:MAN;editing=true;
      info(edit==MAN?UI("ОК / РУЧНОЙ"):UI("ОК / АВТО РАСЧЕТ"));
      return;
    }
    if(mode==MAN){
      if(a&&inheritedFan){manualF=(transferFan+2)/5*5;inheritedFan=false;}
      if(b&&inheritedPump){manualP=(transferPump+2)/5*5;inheritedPump=false;}
      manualF=constrain(manualF+POWER_STEP*a,0,100);
      if(!enabled[1]){manualP=0;if(b)info(UI("НАСОС ЗАБЛОКИРОВАН"));}
      else if(!running()||manualP>0)manualP=constrain(manualP+POWER_STEP*b,0,100);
      else if(b)info(UI("НАСОС / НОВЫЙ ПУСК"));
    }else if(mode==AUTO_VIEW){
      if(a)airTarget=constrain(airTarget+a,1,50);
      if(b&&(!running()||cutoff>1))waterTarget=constrain(waterTarget+b,1,running()?cutoff-1:119);
      airBand=min(airBand,airTarget);waterBand=min(waterBand,waterTarget);
    }else{
      testA=constrain(testA+a,0,50);testK=constrain(testK+b,0,120);
    }
    if(go)startRun(t);
    return;
  }
  int delta=int(down)-int(up);
  if(page==GRAPHS){
    graphSpan=(graphSpan+4+a+delta)%4;
    graphChannel=(graphChannel+3+b+int(ok))%3;
    return;
  }
  if(page==JOURNAL)journalPreview.update(journalAge);
  if(page==STATS||page==JOURNAL){
    if(ok){
      if(editing){
        if(page==STATS)stats::reset();
        else {diag::enqueue(diag::Cleared);journalAge=0;}
      }
      editing=!editing;
    }
    if(!editing){
      if(page==STATS&&(a||b||delta))dayStats=!dayStats;
      if(page==JOURNAL)journalAge=constrain(journalAge+a+b+delta,0,diag::capacity-1);
    }
    return;
  }
  if(page==TABLE){if(ok){page=parentPage;cursor=parentCursor;}return;}
  if(editing){
    if(page==SYSTEM){
      if(ok){
        config::apply(config::defaults);
        pinMode(IR,INPUT_PULLUP);dark=proved=light=false;
        buzzer::clear();editing=false;home();
      }
    }else{
      changeEdit(a+b-delta);
      if(ok&&edit>=-10)saveEdit();
    }
    return;
  }
  int count=itemCount();
  cursor=(cursor+count+a+delta)%count;
  if(page==MENU){
    if(ok){menuCursor=cursor;page=menuPages[cursor];cursor=0;}
  }else if(ok||b){
    if(pageAction(t)||(!ok&&page==SYSTEM))return;
    if(page==SYSTEM){editing=true;return;}
    edit=getValue(cursor);editing=true;changeEdit(b);
  }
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
  if(row==7&&hasNote)copyText(s,note);
  else if(page==HOME){
    if(mode==DEMO){format(a,sizeof a,UI("%d °С"),testA);format(k,sizeof k,UI("%d °С"),testK);}
    switch(row){
      case 0:if(alarm){strcpy(s,causes[alarm]);color=0xf800;}
        else if(waiting())copyText(s,UI("АВТО / ЖДУ ИК"));
        else format(s,sizeof s,UI("%s / %s"),modes[mode],running()?(mode==DEMO?"ИМИТАЦИЯ":"КОМАНДЫ"):"СТОП");break;
      case 1:format(s,sizeof s,UI("ВОЗДУХ %s / %d"),a,airTarget);break;
      case 2:format(s,sizeof s,UI("АНТИФРИЗ %s / %d"),k,waterTarget);break;
      case 3:format(s,sizeof s,UI("ВЕНТИЛЯТОР %3d%% / %3d%%"),shownFan(),mode==MAN?manualFanGoal():goalF);color=0x07ff;break;
      case 4:format(s,sizeof s,UI("НАСОС %3d%% / %3d%%"),shownPump(),mode==MAN?manualPumpGoal():goalP);color=0xfd20;break;
      case 5:if(mode!=MAN)format(s,sizeof s,UI("СТУПЕНЬ %d / 6"),stage);
        else copyText(s,UI("ИК ВНЕ РУЧНОГО РЕЖИМА"));break;
      case 6:if(alarm)copyText(s,valveCloseRequested()?UI("Д39 / КОМАНДА ЗАКР."):UI("Д39 / КОМАНДА ОТКР."));
        else if(mode==DEMO)copyText(s,UI("ТОЛЬКО РАСЧЕТ"));
        else if(!enabled[1])copyText(s,UI("ТОЛЬКО ВЕНТИЛЯТОР"));
        else if(!cutoff)copyText(s,UI("ЗАЩИТА НЕ НАСТРОЕНА"));
        else format(s,sizeof s,UI("ОТСЕЧКА %d °С"),cutoff);break;
      default:if(alarm)strcpy(s,resetReady?"СБРОС / СТОП НА 2 С":"МЕНЮ / ОТСЕЧКА");
        else if(config::failed||diag::journalError||stats::memoryError)copyText(s,UI("ОШИБКА ЗАПИСИ"));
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
    if(row==7)copyText(s,UI("ВВЕРХ / ОК / НАЗАД"));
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
    else if(row==1)strcpy(s,found?diag::eventText(entry.code):journalPreview.pending?"ЧТЕНИЕ ЖУРНАЛА":"НЕТ ЗАПИСИ");
    else if(found){
      if(row==2)format(s,sizeof s,UI("%lu / КОД %u"),(unsigned long)entry.seq,entry.detail);
      if(row==3)format(s,sizeof s,UI("ОБЩАЯ %lu С"),(unsigned long)entry.total);
      if(row==4)format(s,sizeof s,UI("ОТ ПУСКА %lu С"),(unsigned long)entry.uptime);
      if(row==5){
        char air[10],water[10];
        if(entry.air==INT16_MIN)copyText(air,UI("--"));else format(air,sizeof air,UI("%d"),entry.air);
        if(entry.water==INT16_MIN)copyText(water,UI("--"));else format(water,sizeof water,UI("%d"),entry.water);
        format(s,sizeof s,UI("А10 %s / К4 %s"),air,water);
      }
      if(row==6)format(s,sizeof s,UI("%s / %u"),entry.mode<=DEMO?modes[entry.mode]:"--",entry.stage);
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
      page==LIMITS?bounds:page==SENS?sensors:page==DISPLAY_PAGE?screenLabels:page==SOUND?soundLabels:
      page==SERVICE?serviceLabels:systemLabels;
    if(!row){
      if(page==LIMITS)copyText(s,UI("ПРЕДЕЛЫ"));
      else if(page==SENS)copyText(s,UI("ДАТЧИКИ"));
      else strcpy(s,menuNames[menuCursor]);
    }else if(row==7){
      if(page==SYSTEM&&editing)copyText(s,UI("ОК / СБРОСИТЬ"));
      else if(hasNote)copyText(s,note);
      else copyText(s,editing?UI("ОК / ПРИМЕНИТЬ"):UI("ОК / ВЫБОР"));
    }else if(row<=itemCount()){
      byte i=row-1;
      bool selected=cursor==i;
      if(selected)color=editing?0xfd20:0x07e0;
      bool value=page==TEMPS||page==LIMITS||page==SENS||(page==REG&&i<4)||
        ((page==PROTECT||page==DISPLAY_PAGE||page==SOUND)&&i<2);
      int v=0;
      if(value)v=selected&&editing?edit:getValue(i);
      if(!value)strcpy(s,labels[i]);
      else if(page==REG&&i==0)format(s,sizeof s,UI("%s / %s"),labels[i],v?"АНТИФРИЗ":"ВОЗДУХ");
      else if(page==SOUND&&i==0)copyText(s,v==1?UI("ЗУММЕР / АКТИВНЫЙ"):v==2?UI("ЗУММЕР / ПАССИВНЫЙ"):UI("ЗУММЕР / ВЫКЛ"));
      else if(page==PROTECT&&(i==0?v==0:v<0))format(s,sizeof s,UI("%s / НЕ ЗАДАНО"),labels[i]);
      else format(s,sizeof s,UI("%s / %d"),labels[i],v);
    }
    if(alarm&&page==PROTECT){
      if(row==2||row==3)s[0]=0;
      if(row==4)format(s,sizeof s,UI("АВАРИЯ / %s"),causes[alarm]);
      if(row==5)format(s,sizeof s,UI("ПОРОГ АВАРИИ %u"),unsigned(diag::faultLimit));
      if(row==6)copyText(s,UI("ПУСК ЗАБЛОКИРОВАН"));
    }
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
