int rotation(byte clk, byte dt, byte index){
  static byte prev[2]={3,3};
  static int8_t sum[2]={0,0};
  static const int8_t step[] PROGMEM={0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
  byte v=(digitalRead(clk)<<1)|digitalRead(dt);
  if((prev[index]^v)==3) sum[index]=0;
  sum[index]+=int8_t(pgm_read_byte(&step[prev[index]*4+v]));
  prev[index]=v;
  if(sum[index]>=4 || sum[index]<=-4){
    int d=sum[index]>0?1:-1;
    sum[index]=0;
    return d;
  }
  return 0;
}

void rampDuty(int& duty,int target,uint32_t& lastStep,uint32_t now,bool urgentReduction=false){
  if(!target||(urgentReduction&&target<duty)){duty=target;return;}
  if(now-lastStep>=80UL){
    lastStep=now;
    duty+=constrain(target-duty,-2,2);
  }
}

byte boundedDuty(int duty,int minimum,int maximum){
  return duty>0?byte(constrain(duty,minimum,maximum)):0;
}

// Applied command only. There is no speed, airflow or fuel-flow feedback.
struct MotorOutput {
  byte forwardPwm, reversePwm, rightEnable, leftEnable;
  byte percent;

  void apply(byte next){
    if(next==percent)return;
    if(!next){
      digitalWrite(rightEnable,LOW);
      digitalWrite(leftEnable,LOW);
      digitalWrite(forwardPwm,LOW);
      digitalWrite(reversePwm,LOW);
    }else{
      digitalWrite(reversePwm,LOW);
      analogWrite(forwardPwm,(next*255U+50U)/100U);
      if(!percent){
        digitalWrite(rightEnable,HIGH);
        digitalWrite(leftEnable,HIGH);
      }
    }
    percent=next;
  }
};
