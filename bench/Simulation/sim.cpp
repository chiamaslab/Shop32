#include "Shop32PulseTest.ino"
void cmd(std::string input){
 for(char ch:input+"\n") {Serial.q.push_back(ch);loop();}
}
int main(){
 setup();
 assert(active==IDLE && pins[15]==HIGH && pins[16]==HIGH);
 for(auto test:{"d1","d2","p5","p4","p3"}){
  cmd(std::string("arm ")+test);
  bool dir=test[0]=='d';
  assert(active==(dir?DIRECT:PCA));
  assert(ticks==4096);
  if(dir)assert(frequency==(test[1]=='1'?1000:2000));
  else assert(int(Wire.regs[254])==test[1]-'0'&&Wire.regs[1]==5&&pins[16]==LOW);
  for(unsigned t:{0,256,512,1024,1536,1792,2048,2185,2188,2304,2560,2816,3072,3328,3584,3712,3840,3968,4032,4095,4096}){
   cmd("set "+std::to_string(t));
   assert(active!=IDLE&&ticks==t);
   if(dir)assert(duty==2*t);
   else {
    assert(Wire.regs[6]==0&&Wire.regs[7]==(t==4096?16:0));
    assert(Wire.regs[8]==(t&255)&&Wire.regs[9]==(t==0?16:((t>>8)&15)));
   }
   clock_ms+=501;loop();
   assert(active!=IDLE);
  }
  cmd("set 2188");cmd("mark 1220.7 437.6");
  assert(active!=IDLE);
  cmd("stop");assert(active==IDLE&&pins[15]==HIGH&&pins[16]==HIGH);
 }
 cmd("arm p4");Wire.regs[1]=4;clock_ms+=501;loop();assert(active==IDLE&&pins[16]==HIGH);
 cmd("arm d1");cmd("set 4097");assert(active==IDLE);
 cmd("arm d2");cmd("set 4095");cmd("mark 0 0");assert(active==IDLE);
 clock_ms=0xfffffff0;cmd("arm d1");clock_ms+=120001;loop();assert(active==IDLE);
 cmd("arm p5");Wire.fail=true;cmd("set 2134");assert(active==IDLE&&pins[16]==HIGH);
 puts("PASS 5 modes, 21-point duty sweep, stop, readback loss, invalid entry, rollover timeout and disconnected bus.");
}
