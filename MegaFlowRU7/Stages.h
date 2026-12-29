#pragma once
const int POWER_STEP=5, MIN_SPAN=5*POWER_STEP;
// Модель: 0 означает остановку, ступени 1..6.
int stage=0,previousK=0;
bool warming=false,limited=false;
uint32_t changeAt=0;
int level(int lo,int hi,int n){
  return n<=0?0:lo+POWER_STEP*(((hi-lo)/POWER_STEP*(n-1)+2)/5);
}
void calculate(uint32_t t,int a,int k,bool first){
  int delta=airTarget*10-a;
  if(first){
    warming=true;limited=false;stage=6;changeAt=t;previousK=k;
  }
  if(delta<=0){
    stage=1;warming=false;limited=k>=waterTarget*4;changeAt=t;previousK=k;
    return;
  }
  if(k>=waterTarget*4){
    warming=false;
    if(!limited){
      limited=true;if(stage>1)--stage;previousK=k;changeAt=t;
    }else if(t-changeAt>=5000UL){
      if(k>previousK && stage>1)--stage;
      previousK=k;changeAt=t;
    }
    return;
  }
  // Разрешить рост лишь после охлаждения на 2 градуса.
  if(limited && k>(waterTarget-2)*4)return;
  limited=false;
  if(warming){stage=6;return;}
  if(t-changeAt<5000UL)return;
  int wanted=constrain(1+delta/10,1,6);
  if(stage<wanted)++stage;
  else if(stage>wanted)--stage;
  changeAt=t;
}
