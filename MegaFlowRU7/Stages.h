#pragma once
const int POWER_STEP=5, MIN_SPAN=5*POWER_STEP;
// Модель: 0 означает остановку, ступени 1..6.
int stage=0,previousK=0;
bool warming=false,limited=false,atTarget=false;
// Defaults follow the RU6 model: 1 °C rise step, 2 °C secondary release, 5 s.
int priorityWater=0,airBand=1,waterBand=2,intervalSec=5;
bool autoHandoff=false;
uint32_t changeAt=0;
int level(int lo,int hi,int n){
  return n<=0?0:lo+POWER_STEP*(((hi-lo)/POWER_STEP*(n-1)+2)/5);
}
// Common scale: twentieths of a degree, exact for both input formats.
void calculate(uint32_t t,int a,int k,bool first){
  int primary=priorityWater?k*5:a*2;
  int secondary=priorityWater?a*2:k*5;
  int target=20*(priorityWater?waterTarget:airTarget);
  int ceiling=20*(priorityWater?airTarget:waterTarget);
  int primaryBand=20*(priorityWater?waterBand:airBand);
  int secondaryBand=20*(priorityWater?airBand:waterBand);
  int deficit=target-primary;
  bool due=t-changeAt>=1000UL*intervalSec;
  if(first){
    warming=true;limited=atTarget=false;stage=6;changeAt=t;previousK=secondary;
    autoHandoff=false;due=false;
    if(deficit<primaryBand){stage=1;warming=false;atTarget=true;}
  }
  if(deficit<=0){
    stage=1;warming=false;atTarget=true;
    changeAt=t;
    limited=secondary>=ceiling || (limited&&secondary>ceiling-secondaryBand);
    return;
  }
  if(limited && secondary>ceiling-secondaryBand && secondary<ceiling)return;
  if(secondary>=ceiling){
    warming=false;
    if(autoHandoff){
      // Arbitrary manual pair: use the lowest stage, capped by the inherited request.
      stage=1;limited=true;changeAt=t;
      return;
    }
    if(!limited || (due && secondary>previousK)){
      if(stage>1)--stage;
    }
    if(!limited || due){previousK=secondary;changeAt=t;}
    limited=true;
    return;
  }
  limited=false;
  if(atTarget && deficit<primaryBand){changeAt=t;return;}
  atTarget=false;
  if(!due)return;
  if(autoHandoff){
    autoHandoff=false;
    // Stage zero is a transfer starting point, never an active auto stage.
    if(stage==0){stage=1;changeAt=t;return;}
  }
  if(warming){stage=6;return;}
  int wanted=constrain(1+deficit/primaryBand,1,6);
  if(stage<wanted)++stage;
  else if(stage>wanted)--stage;
  changeAt=t;
}
