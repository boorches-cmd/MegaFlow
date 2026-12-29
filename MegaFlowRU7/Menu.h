#pragma once
const char* modes[]={"РУЧНОЙ","АВТО РАСЧЕТ","МОДЕЛЬ"};
const char* menuNames[]={"РЕЖИМ","ТЕМПЕРАТУРЫ","ПРЕДЕЛЫ","ДАТЧИКИ","ШЕСТЬ СТУПЕНЕЙ","РЕГУЛИРОВАНИЕ","СЕРВИС","ЖУРНАЛ","ГРАФИКИ","СТАТИСТИКА"};
const char* temps[]={"ВОЗДУХ","АНТИФРИЗ","ОТСЕЧКА","ИК ЦИФ"};
const char* bounds[]={"ВЕНТ МИН","ВЕНТ МАКС","НАСОС МИН","НАСОС МАКС"};
const char* sensors[]={"ВОЗДУХ","АНТИФРИЗ","ИК"};
const char* causes[]={"","ОШИБКА ТЕРМОПАРЫ","ПЕРЕГРЕВ","НЕТ ИК","МОДЕЛЬ / НЕТ ДАННЫХ","МОДЕЛЬ / ПЕРЕГРЕВ","ПАМЯТЬ АВАРИЙ","ВНЕШНЯЯ БЛОКИРОВКА"};
int* settings[]={&airTarget,&waterTarget,&cutoff,&polarity,&fminPct,&fmaxPct,&pminPct,&pmaxPct};
bool editing=false;
int journalAge=0;
bool dayStats=false;
#include "GraphView.h"
const char* regulation[]={"ПРИОРИТЕТ","ГИСТ. ВОЗДУХ","ГИСТ. АНТИФРИЗ","ИНТЕРВАЛ"};
int* regValues[]={&priorityWater,&airBand,&waterBand,&intervalSec};
int getValue(){
  if(page==MENU)return mode;
  if(page==SENS)return enabled[cursor];
  if(page==REG)return *regValues[cursor];
  return *settings[(page==TEMPS?0:4)+cursor];
}
void changeEdit(int d){
  if(!d)return;
  if(page==MENU){edit=constrain(edit+d,0,1);return;}
  if(page==SENS){edit=constrain(edit+d,0,1);return;}
  if(page==REG){
    int hi[]={1,airTarget,waterTarget,255};
    edit=constrain(edit+d,cursor==0?0:1,hi[cursor]);return;
  }
  if(page==TEMPS){
    int hi[]={50,119,120,1};
    edit=constrain(edit+d,cursor==3?0:1,hi[cursor]);return;
  }
  int other=*settings[4+(cursor^1)];
  if(cursor%2)edit=constrain(edit+POWER_STEP*d,other+MIN_SPAN,100);
  else edit=constrain(edit+POWER_STEP*d,0,other-MIN_SPAN);
}
void saveEdit(uint32_t t){
  if(page==MENU){
    if(edit==AUTO_VIEW&&(!critical()||!enabled[0])){info("ВКЛЮЧИТЕ ДАТЧИКИ");return;}
    if(!selectRunMode(edit,t))return;
    editing=false;hasNote=false;return;
  }else if(page==SENS){
    enabled[cursor]=edit;
    if(!edit){mode=MAN;manualF=manualP=0;}
  }else if(page==REG){
    *regValues[cursor]=edit;
  }else{
    *settings[(page==TEMPS?0:4)+cursor]=edit;
    airBand=min(airBand,airTarget);waterBand=min(waterBand,waterTarget);
    if(page==TEMPS&&cursor==3)pinMode(IR,polarity==0?INPUT_PULLUP:INPUT);
  }
  dark=proved=light=false;
  editing=false;hasNote=false;
}
void controls(uint32_t t){
  int a=rotation(26,27,0),b=rotation(28,32,1);
  bool back=keyEvent(0,t),up=keyEvent(1,t),down=keyEvent(2,t),ok=keyEvent(3,t),go=keyEvent(4,t);
  if(alarm&&ok)buzzer::acknowledge();
  if(!alarm&&(back||up||down||ok||go))buzzer::play(buzzer::Key,t);
  // Виртуальную температуру нужно уметь снизить при аварии модели.
  if(alarm==5 && mode==DEMO)testK=constrain(testK+b,0,120);
  if(!digitalRead(31)||!digitalRead(29)||alarm){
    stopRun();home();editing=false;return;
  }
  if(back){
    hasNote=false;
    if(editing){editing=false;return;}
    if(page==HOME){page=MENU;cursor=0;}
    else if(page==MENU)home();
    else {cursor=page-1;page=MENU;}
    return;
  }
  if(page==HOME){
    if(editing){
      if(!hasNote){editing=false;return;}
      if(ok){
        if(selectRunMode(edit,t))hasNote=false;
        editing=false;
      }
      return;
    }
    if(ok&&mode!=DEMO){
      edit=mode==MAN?AUTO_VIEW:MAN;
      editing=true;
      info(edit==MAN?"ОК / РУЧНОЙ":"ОК / АВТО РАСЧЕТ");
      return;
    }
    if(mode==MAN){
      if(a&&inheritedFan){manualF=(transferFan+2)/5*5;inheritedFan=false;}
      if(b&&inheritedPump){manualP=(transferPump+2)/5*5;inheritedPump=false;}
      manualF=constrain(manualF+POWER_STEP*a,0,100);
      if(!critical()){manualP=0;if(b)info("НАСОС ЗАБЛОКИРОВАН");}
      else if(!running()||manualP>0)manualP=constrain(manualP+POWER_STEP*b,0,100);
      else if(b)info("НАСОС / НОВЫЙ ПУСК");
    }else if(mode==DEMO){
      testA=constrain(testA+a,0,50);testK=constrain(testK+b,0,120);
    }
    if(go)startRun(t);
    return;
  }
  if(page==GRAPHS){
    graphSpan=(graphSpan+4+a+int(down)-int(up))%4;
    graphChannel=(graphChannel+3+b+int(ok))%3;
    return;
  }
  if(page==STATS){
    if(ok){
      if(editing)stats::reset();
      editing=!editing;
    }
    if(!editing&&(a||b||up||down))dayStats=!dayStats;
    return;
  }
  if(page==JOURNAL){
    if(ok){
      if(editing){diag::enqueue(diag::Cleared);journalAge=0;}
      editing=!editing;
    }
    if(!editing)journalAge=constrain(journalAge+a+b+int(down)-int(up),0,diag::capacity-1);
    return;
  }
  if(page==SERVICE){
    if(ok){
      if(running())info("СНАЧАЛА СТОП");
      else {selectRunMode(mode==DEMO?MAN:DEMO,t);home();}
    }
    return;
  }
  if(page==TABLE){if(ok){page=MENU;cursor=4;}return;}
  int d=(down?1:0)-(up?1:0);
  if(editing){
    changeEdit(a+b-d);
    if(ok&&edit>=0)saveEdit(t);
    return;
  }
  int count=page==MENU?10:page==SENS?3:4;
  cursor=(cursor+count+a+d)%count;
  if(page==MENU && cursor && ok){
    page=cursor+1;cursor=0;
    return;
  }
  if((ok||b) && !(page==MENU&&cursor)){
    if(running()&&page!=MENU){info("СНАЧАЛА СТОП");return;}
    edit=getValue();editing=true;changeEdit(b);
  }
}
#include "Dashboard.h"
void render(uint32_t t){
  static byte row=0,prev=255;
  static uint32_t last=0;
  if(hasNote&&t-noteAt>=2200UL)hasNote=false;
  bool painted=false;
#if PANEL
  if(prev!=page&&(prev==GRAPHS||page==GRAPHS))dash::lastScreen=255;
  painted=dash::active(t);
  if(page==GRAPHS&&!painted)plot::draw();
  if(page!=GRAPHS)plot::shown=false;
#endif
  if(prev!=page){row=0;prev=page;}
  if(t-last<17)return;
  last=t;
  char s[90]={},a[16],k[18];uint16_t color=0xffff;
  if(!enabled[0])strcpy(a,"ВЫКЛ");
  else if(!validA(t))strcpy(a,"ОШИБКА");
  else snprintf(a,sizeof a,"%d.%d °С",air10/10,air10%10);
  if(!enabled[1])strcpy(k,"ВЫКЛ");
  else if(!validK(t))strcpy(k,"ОШИБКА");
  else snprintf(k,sizeof k,"%d.%02d °С",coolant4/4,coolant4%4*25);
  if(row==0)color=0x07ff;
  if(row==7)color=0xfd20;
  if(row==7&&hasNote)strcpy(s,note);
  else if(page==HOME){
    if(mode==DEMO){snprintf(a,sizeof a,"%d °С",testA);snprintf(k,sizeof k,"%d °С",testK);}
    switch(row){
      case 0:if(alarm){strcpy(s,causes[alarm]);color=0xf800;}
        else if(waiting())strcpy(s,"АВТО / ЖДУ ИК");
        else if(preview)strcpy(s,"РУЧНОЙ / НАСОС ИМИТ");
        else snprintf(s,sizeof s,"%s / %s",modes[mode],running()?"ИМИТАЦИЯ":"СТОП");break;
      case 1:snprintf(s,sizeof s,"ВОЗДУХ %s / %d",a,airTarget);break;
      case 2:snprintf(s,sizeof s,"АНТИФРИЗ %s / %d",k,waterTarget);break;
      case 3:snprintf(s,sizeof s,"ВЕНТИЛЯТОР %3d%% / %3d%%",fan,mode==MAN?manualFanGoal():goalF);color=0x07ff;break;
      case 4:snprintf(s,sizeof s,preview?"ИМИТАЦИЯ   %3d%% / %3d%%":"НАСОС      %3d%% / %3d%%",pump,mode==MAN?manualPumpGoal():goalP);color=0xfd20;break;
      case 5:if(mode!=MAN)snprintf(s,sizeof s,"СТУПЕНЬ %d / 6",stage);
        else snprintf(s,sizeof s,"ИК %s / РЕЛЕ ВЫКЛ",!enabled[2]?"ВЫКЛ":proved?"ДА":"НЕТ");break;
      case 6:if(preview)strcpy(s,"ВЫХОД НАСОСА ВЫКЛ");
        else if(mode!=MAN)strcpy(s,"ТОЛЬКО РАСЧЕТ");
        else if(!critical())strcpy(s,"ТОЛЬКО ВЕНТИЛЯТОР");
        else if(!cutoff||polarity<0)strcpy(s,"ЗАЩИТА НЕ НАСТРОЕНА");
        else snprintf(s,sizeof s,"СТЕНД / ОТСЕЧКА %d °С",cutoff);break;
      default:if(alarm)strcpy(s,resetReady?"СБРОС / СТОП НА 2 С":"УСТРАНИТЕ ПРИЧИНУ");
        else if(config::failed||diag::journalError||stats::memoryError)strcpy(s,"ОШИБКА ЗАПИСИ");
        else if(diag::waterBad)strcpy(s,"ОШИБКА АНТИФРИЗА");
        else if(diag::airBad)strcpy(s,"ПРОВЕРЬТЕ ДАТЧИК ВОЗДУХА");
        else if(config::dirty||config::step)strcpy(s,"ОЖИДАНИЕ ЗАПИСИ");
        else if(running())strcpy(s,"ВЫХОДЫ ВЫКЛ");
        else strcpy(s,"МЕНЮ / КНОПКА 38");
    }
  }else if(page==GRAPHS){
    const char* spans[]={"15 МИН","1 Ч","6 Ч","24 Ч"};
    const char* channels[]={"ВОЗДУХ","АНТИФРИЗ","СТУПЕНЬ"};
    if(row==0)snprintf(s,sizeof s,"%s / %s",channels[graphChannel],spans[graphSpan]);
#if PANEL
    if(row==1)snprintf(s,sizeof s,"ШКАЛА %d / %d",graphLow-(graphChannel==2?0:20),graphHigh-(graphChannel==2?0:20));
#else
    if(row>0&&row<7){
      byte value=history::get(graphSpan,row-1,graphChannel);
      if(value!=history::missing)snprintf(s,sizeof s,"ТОЧКА %u / %d",row,value-(graphChannel==2?0:20));
    }
#endif
    if(row==7)strcpy(s,"ВВЕРХ / ОК / НАЗАД");
  }else if(page==STATS){
    stats::Record totals=dayStats?stats::lastDay():stats::counts;
    if(row==0)strcpy(s,dayStats?"ПОСЛЕДНИЕ 24 Ч":"СТАТИСТИКА / ВСЕ");
    if(row==1)snprintf(s,sizeof s,"КОНТРОЛЛЕР %lu С",(unsigned long)(totals.total-totals.resetAt));
    if(row==2)snprintf(s,sizeof s,"ИМИТАЦИЯ %lu С",(unsigned long)totals.virtualRun);
    if(row==3)snprintf(s,sizeof s,"МОДЕЛЬ %lu С",(unsigned long)totals.modelRun);
    if(row==4)strcpy(s,"ОБОРУД. НЕТ ДАННЫХ");
    if(row==5)snprintf(s,sizeof s,"П %lu / С %lu / А %lu",(unsigned long)totals.starts,(unsigned long)totals.stops,(unsigned long)totals.faults);
    if(row==6)snprintf(s,sizeof s,"СЕАНС %lu С",(unsigned long)(running()?stats::session:0));
    if(row==7)strcpy(s,editing?"ОК / СБРОСИТЬ":"ОК / СБРОС");
  }else if(page==JOURNAL){
    diag::Entry entry;
    bool found=diag::entryAt(journalAge,entry);
    if(row==0)strcpy(s,"ЖУРНАЛ СОБЫТИЙ");
    else if(row==7)strcpy(s,editing?"ОК / УДАЛИТЬ ЖУРНАЛ":"ОК / ОЧИСТИТЬ");
    else if(row==1)strcpy(s,found?diag::eventText(entry.code):"НЕТ ЗАПИСИ");
    else if(found){
      if(row==2)snprintf(s,sizeof s,"НОМЕР %lu / КОД %u",(unsigned long)entry.seq,entry.detail);
      if(row==3)snprintf(s,sizeof s,"ОБЩАЯ %lu С",(unsigned long)entry.total);
      if(row==4)snprintf(s,sizeof s,"ОТ ПУСКА %lu С",(unsigned long)entry.uptime);
      if(row==5)snprintf(s,sizeof s,"А %d / К %d",entry.air,entry.water);
      if(row==6)snprintf(s,sizeof s,"%s / %u",modes[entry.mode],entry.stage);
    }
  }else if(row==0){
    strcpy(s,page==MENU?"МЕНЮ":page==TEMPS?"ТЕМПЕРАТУРЫ И ЗАЩИТА":page==LIMITS?"ПРЕДЕЛЫ СТУПЕНЕЙ":page==SENS?"ДАТЧИКИ":page==REG?"РЕГУЛИРОВАНИЕ":page==SERVICE?"СЕРВИС / БЕЗ ВЫХОДОВ":"СТУПЕНЬ   ВЕНТ   НАСОС");
  }else if(page==SERVICE){
    if(row==1)strcpy(s,mode==DEMO?"ОК / ВЫЙТИ ИЗ МОДЕЛИ":"ОК / ВКЛЮЧИТЬ МОДЕЛЬ");
    else if(row==2)snprintf(s,sizeof s,"ВОЗДУХ %s",a);
    else if(row==3)snprintf(s,sizeof s,"АНТИФРИЗ %s",k);
    else if(row==4)snprintf(s,sizeof s,"ИК АН %d / ЦИФ %d",irRaw,irLevel);
  }else if(page==MENU){
    byte i=min(max(int(cursor)-3,0),3)+row-1;
    if(i==0)snprintf(s,sizeof s,"РЕЖИМ / %s",modes[editing?edit:mode]);
    else strcpy(s,menuNames[i]);
    if(cursor==i)color=0x07e0;
  }else if(row==7){
    strcpy(s,running()?"ПРОСМОТР / СТОП 31":editing?"ОК ПРИМЕНИТЬ / НАЗАД":"ОК ВЫБОР / НАЗАД");
  }else if(page==TABLE){
    snprintf(s,sizeof s,"%d          %3d%%   %3d%%",row,level(fminPct,fmaxPct,row),level(pminPct,pmaxPct,row));
    if(stage==row)color=0x07e0;
  }else{
    byte i=row-1;
    bool sel=cursor==i;
    if(sel)color=editing?0xfd20:0x07e0;
    if(page==MENU){
      if(!i)snprintf(s,sizeof s,"РЕЖИМ / %s",modes[editing?edit:mode]);
      else strcpy(s,menuNames[i]);
    }else if(page==REG&&i<4){
      int value=sel&&editing?edit:*regValues[i];
      if(i==0)snprintf(s,sizeof s,"%s / %s",regulation[i],value?"АНТИФРИЗ":"ВОЗДУХ");
      else snprintf(s,sizeof s,"%s / %d %s",regulation[i],value,i==3?"С":"°С");
    }else if(page==REG){
      // No extra rows in this settings page.
    }else if(page==SENS){
      if(i<3)snprintf(s,sizeof s,"%s / %s",sensors[i],(sel&&editing?edit:enabled[i])?"ВКЛ":"ВЫКЛ");
      else if(i==3)snprintf(s,sizeof s,"ВОЗДУХ %s",a);
      else if(i==4)snprintf(s,sizeof s,"АНТИФРИЗ %s",k);
      else if(enabled[2])snprintf(s,sizeof s,"ИК АН %d / ЦИФ %d",irRaw,irLevel);
      else strcpy(s,"ИК ВЫКЛ");
    }else if(i<4){
      int v=editing&&sel?edit:*settings[(page==TEMPS?0:4)+i];
      if(page==LIMITS)snprintf(s,sizeof s,"%s / %d%%",bounds[i],v);
      else if(i==3&&v<0)strcpy(s,"ИК ЦИФ / ВЫБРАТЬ");
      else if(i==2&&!v)strcpy(s,"ОТСЕЧКА / ЗАДАТЬ");
      else snprintf(s,sizeof s,"%s / %d%s",temps[i],v,i==3?"":" °С");
    }else if(i==4)strcpy(s,page==LIMITS?"ШАГ 5% / РАЗМАХ ОТ 25%":"ОТСЕЧКА ВЫШЕ ЦЕЛИ");
    else if(page==TEMPS&&!enabled[2])strcpy(s,"ИК ВЫКЛ");
    else if(page==TEMPS)snprintf(s,sizeof s,"СЕЙЧАС ЦИФ %d",irLevel);
  }
  Serial.println(s);if(!painted&&(page!=GRAPHS||row<2||row==7))lcd::update(row,s,color);row=(row+1)%8;
}
