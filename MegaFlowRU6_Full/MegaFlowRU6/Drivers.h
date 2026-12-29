int rotation(byte clk, byte dt, byte index){
  static byte prev[2]={3,3};
  static int8_t sum[2]={0,0};
  static const int8_t step[]={0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
  byte v=(digitalRead(clk)<<1)|digitalRead(dt);
  if((prev[index]^v)==3) sum[index]=0;
  sum[index]+=step[prev[index]*4+v];
  prev[index]=v;
  if(sum[index]>=4 || sum[index]<=-4){
    int d=sum[index]>0?1:-1;
    sum[index]=0;
    return d;
  }
  return 0;
}
void outputLevel(byte pwm,byte enable,int pct){
  if(pct==0){
    digitalWrite(enable,LOW); digitalWrite(enable+1,LOW);
    digitalWrite(pwm,LOW);
  }else{
    analogWrite(pwm,(pct*255L+50)/100);
    digitalWrite(enable,HIGH); digitalWrite(enable+1,HIGH);
  }
}
