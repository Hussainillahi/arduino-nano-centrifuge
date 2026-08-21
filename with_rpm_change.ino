#include <TM1637Display.h>
#include <Servo.h>

Servo esc;
//encoder
#define outputA 4
#define outputB 5
volatile int ENC_pin = 2; //define interrupt pin to 2
// 4-digital display pins (Digital Pins)for Time
#define CLKA 11
#define DIOA 12

// 4-digital display pins (Digital Pins)for RPM
#define CLKB 8
#define DIOB 9
TM1637Display displayA(CLKA, DIOA);
TM1637Display displayB(CLKB, DIOB);

volatile byte last_state=1;
volatile byte curr_state=0;
volatile byte last_RPM_state=0;
volatile byte curr_RPM_state=1;
int sel_count=0;
int timerSet = 0;
int aState;
int aLastState;
int modeState=10;  
int modeStateLast=0;

unsigned long minSetA = 1;
unsigned long secSetA = 7;
unsigned long RpmSetB = 0;
int show_cnt =0;
//unsigned long RpmSetB = 99;

volatile unsigned long timeA = 0;
volatile unsigned long time0 = 0;
volatile int val=RpmSetB;
int enSwStatus=1;
int enSwStatusLast=1;
int RPM_pin = 3; //define interrupt pin to 3
volatile int sel_cnt=0;
volatile int mode=0;

volatile unsigned int RPM = 0, RPM_old=0; // To make sure variables shared between an ISR
volatile float Rtime = 0;
volatile unsigned int cap_i = 0;
volatile unsigned int b[16];
float rpm = 0;
volatile bool Print_OK = false;
volatile unsigned int C1 = 0, C2 = 0, rpm_i=0, overflowCount = 0;
volatile unsigned int ovfCountC1 = 0, ovfCountC2 = 0;
volatile unsigned long T_cnt = 0;
volatile int prt_cnt=0;
volatile bool state3=false;
uint8_t segOff[]={false,false};
int var;
void setup() {
  displayA.setBrightness(4);
displayA.clear();
delay(1000);
displayB.setBrightness(4);
displayB.clear();

pinMode (outputA,INPUT);
aLastState = digitalRead(outputA);
  pinMode(A0,INPUT);
  Serial.begin(9600);

  //displayB.showNumberDec(1000, true, 4, 0);
  //Timer 2:  overflow interrupt
  TCCR2A = 0;  //reset Timer 2 control registers
  TCCR2B = 0;
  TCNT2= 0;              //reset Timer 1 counter register
  TCCR2B |= 0b00000100;   //64 prescaler, rising edge, noise canceler
  TIMSK2 |= 0b00000001;   //enable input capture & overflow interrupts
  //TIFR2 = 0x00;
  //Set External Interrupts
   pinMode(3, INPUT);
   pinMode(10, OUTPUT);
   attachInterrupt(digitalPinToInterrupt(3), RPM_ISR, RISING);
   attachInterrupt(digitalPinToInterrupt(ENC_pin), isr_ENC, FALLING);
esc.attach(13);
esc.write(30);
}

//-----------------------------
ISR(TIMER2_OVF_vect)
{
  overflowCount++;
}

// Interrupt Service Routine for Phase 1

void RPM_ISR()
{
  detachInterrupt(digitalPinToInterrupt(3));
  cap_i++;
  rpm_i++;
  if (cap_i == 1)
  {
    //TCNT2=0;
    digitalWrite(10,HIGH);
    C1 = TCNT2;
    ovfCountC1 = overflowCount;
  }
  if (cap_i == 2)// && overflowCount >= 3)
  {
    C2 = TCNT2;
    ovfCountC2 = overflowCount;
    digitalWrite(10,LOW);
    //T_cnt = ovfCountC2 * 255 + C2;
    T_cnt = 255 - C1 + (ovfCountC2 - ovfCountC1 - 1) * 255 + C2;
    Rtime = float(T_cnt) * 4.0e-6;
    rpm = 60 / Rtime;
    RPM = int(rpm);
    cap_i = 0;
    C1 = 0;
    C2 = 0;
    overflowCount = 0;
    Print_OK=1;    
  }
   attachInterrupt(digitalPinToInterrupt(3), RPM_ISR, RISING);
}

int average(void)
{  // read 16 - sort, keep middle 8 average
 unsigned int i=0, accum=0;  
 unsigned int s=0, didswap=1;
   while(didswap){  // bubble sort
     didswap=0;
     for (i=0; i<15; i++){ // i 0-15
      if(b[(i)]>b[(i+1)]){ // if low element greater than next  -do  swap
           s=b[i]; // hold upper
           b[i]=b[(1+i)];
           b[(1+i)]=s;
           didswap=1;
      } // ~if
     } // ~for
    } // ~while
   // now sort and keep middle 8 values
   //for (i=4; i<12; i++){  accum +=b[i];  }
   //return(accum>>3);
   for (i=7; i<10; i++){  accum +=b[i];  }
   return(accum/3);
}
//ISR function of Encoder
void isr_ENC()
{
  detachInterrupt(digitalPinToInterrupt(ENC_pin));
  curr_state=digitalRead(2);
  if (curr_state==0 && last_state==1)sel_cnt++;
  if (sel_cnt==1) mode=1;
  if (sel_cnt==2) mode=2;
  if (sel_cnt==3) mode=3;
  if (sel_cnt==4)
  {
    mode=4;
    sel_cnt=0;
    timeA=0;
    time0=millis();
    if (RpmSetB == 1) {
    esc.write(1900);
} else if (RpmSetB == 2) {
  esc.write(1950);
} else if (RpmSetB == 3) {
  esc.write(2000);
}else if(RpmSetB == 4){
  esc.write(72);
}else if(RpmSetB == 5){
  esc.write(73);
}else if(RpmSetB == 6){
  esc.write(74);
}else if(RpmSetB == 7){
  esc.write(30);
}else if(RpmSetB == 8){
  
}
    }
  
  
  
  //Serial.println(curr_state);
  //Serial.println(sel_cnt);
  //Serial.println(mode);
  attachInterrupt(digitalPinToInterrupt(ENC_pin), isr_ENC, FALLING);


}

// Number between 1-59
int setNum(int num) {
   aState = digitalRead(outputA);
   if (aState != aLastState){    
     if (digitalRead(outputB) != aState) {
       num ++;
       if(num>59){
          num=0;
        }
     } else {
       if(num>0){
         num --;
         if(num<1){
           num=59;
          }
       }
     }
   }
   aLastState = aState;
   return num;
 }
 void displayBlinkA( int pos){
 
     if ((millis()*5/1000)%2==0){
        displayA.setSegments(segOff, 2, pos);
     } else displayA.showNumberDecEx(minSetA*100 + secSetA, 0b01000000, true, 4, 0);

 
 }
 void displayBlinkB( int pos){
 
     if ((millis()*5/1000)%2==0){
        displayB.setSegments(segOff, 1, pos);
     } else displayB.showNumberDecEx(RpmSetB*1000 + 0, 0b00000000, false, 4, 0);

 
 }
 long timeDisplay(long timeRun){
    long min_t=0;
    long sec_t=0;
   
        min_t= (minSetA*60+secSetA-timeRun/1000)/60;
        sec_t = (minSetA*60+secSetA-timeRun/1000)%60;
        //Serial.println(sec_t);
   
  return min_t*100 + sec_t;
 }
 
  int timeOut(){
  int isTimeOut=0;
  if (timeA>(minSetA*60+secSetA)*1000){
    isTimeOut=1;
  }
  return isTimeOut;
 }
 
 


void loop(){

  var=analogRead(A0);
   if(var>500)
   {
    //Serial.println("detect");//open 
    esc.write(30);
    mode=0;
   }
   else
   //Serial.println("not dectect");
    if (mode==1)
  {
    minSetA=setNum(minSetA);
    displayBlinkA(0);
    displayA.showNumberDecEx(minSetA*100 + secSetA, 0b01000000, true, 4, 0);
    last_state=digitalRead(2);
  }
  if (mode==2)
  {
    secSetA=setNum(secSetA);
    displayBlinkA(2);
    displayA.showNumberDecEx(minSetA*100 + secSetA, 0b01000000, true, 4, 0);
    last_state=digitalRead(2);
  }
  if (mode==3)
  {
    RpmSetB=setNum(RpmSetB);
    displayBlinkB(0);
    displayB.showNumberDecEx(RpmSetB*1 + 000, 0b00000000, false, 1, 0);
    last_state=digitalRead(2);
  }
 
  if (mode==4)
  {
    timeA = millis()-time0;
     displayA.showNumberDecEx(timeDisplay(timeA), 0b01000000, true, 4, 0);
    //delay(5);
    last_state=digitalRead(2);
    if (Print_OK==1 && rpm_i>=20)
    {
      detachInterrupt(digitalPinToInterrupt(3));
      cap_i=25;
      displayB.showNumberDec(RPM);
      Print_OK==0;
      rpm_i=0;
      cap_i=0;
      attachInterrupt(digitalPinToInterrupt(3), RPM_ISR, RISING);
    }
  
    if (timeA>(minSetA*60+secSetA)*1000)
    {
      esc.write(30);
      mode=0;
      last_state=1;
      curr_state=0;
      delay(100);
      displayB.showNumberDec(0);
    }
  }
}
   
