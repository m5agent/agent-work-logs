// M5Stack Open Day. Offline, silent, original looping pixel animation.
#include <M5Unified.h>

#if defined(ARDUINO_M5STACK_COREMATRIX)
constexpr int W=16, H=16, light=85;
constexpr auto board=m5::board_t::board_M5CoreMatrix;
const char *model="CoreMatrix";
#elif defined(ARDUINO_M5STACK_STICKS3)
constexpr int W=135, H=240, light=85;
constexpr auto board=m5::board_t::board_M5StickS3;
const char *model="StickS3";
#elif defined(ARDUINO_M5STACK_STOPWATCH)
constexpr int W=468, H=468, light=65;
constexpr auto board=m5::board_t::board_M5StopWatch;
const char *model="StopWatch";
#else
#error Select a supported M5 board
#endif

// Art is rasterized offscreen and transferred as a single RGB565 frame.
uint16_t *pixels;
constexpr uint16_t ice=0xFFFF, aqua=0x07FF, red=0xFA45, dark=0x0022, blue=0x143F;
void rect(int x, int y, int w, int h, uint16_t color) {
  for (int j=max(0,y);j<min(y+h,H);j++)
    for(int i=max(0,x);i<min(x+w,W);i++) pixels[j*W+i]=color;
}
void dot(int x,int y,int r,uint16_t color) {
  for(int j=-r;j<=r;j++){
    int a=sqrtf(r*r-j*j);
    rect(x-a,y+j,2*a+1,1,color);
  }
}
// Hand-cut 5x7 letters used on the three displays.
const char alphabet[]="M5OPEN DAYI";
const uint8_t glyph[][7]={
 {17,27,21,21,17,17,17},{31,16,16,30,1,1,30},
 {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {31,16,16,30,16,16,31},{17,25,25,21,19,19,17},
 {},{30,17,17,17,17,17,30},{14,17,17,31,17,17,17},
 {17,17,10,4,4,4,4},{31,4,4,4,4,4,31}
};
void word(const char *text,int x,int y,int scale,uint16_t c){
  for(;*text;text++,x+=6*scale){
    const uint8_t *g=glyph[strchr(alphabet,*text)-alphabet];
    for(int j=0;j<7;j++) for(int i=0;i<5;i++)
      if(g[j]&(16>>i)) rect(x+i*scale,y+j*scale,scale,scale,c);
  }
}
void matrixArt(uint32_t ms){
  int phase=ms%10400;
  if(phase<2400){
    word("M5",2,4,1,ice);
    rect((ms/75)%20-4,13,5,1,ice);
  } else if(phase<5400) {
    int x=(int)roundf(2*sinf(ms*0.004f));
    int h=phase%1700>1550?1:5;
    rect(3+x,5-h/2,3,h,ice);rect(10+x,5-h/2,3,h,ice);
    rect(4,10,2,2,ice);rect(10,10,2,2,ice);rect(6,12,4,1,ice);
  } else {
    word("OPEN DAY",16-(phase-5400)/76,4,1,ice);
    rect(2,14,12,1,ice);
  }
}
void robot(uint32_t ms){
  float t=ms*.001f;
  word("M5",40,14,5,red);
  int y=68+roundf(6*sinf(t*3));
  rect(65,y-13,5,18,ice);dot(67,y-14,6,red);
  rect(6,y+23,123,30,red);rect(14,y+7,107,63,ice);rect(21,y,93,77,ice);
  rect(22,y+12,91,51,dark);rect(27,y+7,81,61,dark);
  int x=roundf(6*sinf(2*t)), h=ms%3350>3160?3:23;
  for(int eye:{44,90}){
    rect(eye-7+x,y+32-h/2,14,h,aqua);
    if(h>3)rect(eye-4+x,y+24,4,4,ice);
  }
  rect(58,y+49,4,4,aqua);rect(73,y+49,4,4,aqua);rect(62,y+53,11,3,aqua);
  for(int i=0;i<17;i++){
    int len=4+int((1+sinf(i*.67f+5*t))*9);
    rect(9+7*i,176-len/2,5,len,i%4==0?ice:blue);
  }
  word("OPEN DAY",21,204,2,ice);
}
void orbit(uint32_t ms){
  float t=ms*.001f;
  for(int k=0;k<3;k++){
    int radius=212-26*k;
    for(int i=0;i<128;i++){
      float a=i*0.049087385f+t*(k==1?-0.52f:.35f);
      int r=i%32<3?0:2+(i%32)/8;
      if(r)dot(234+cosf(a)*radius,234+sinf(a)*radius,r,k==0?red:k==1?aqua:blue);
    }
  }
  for(int i=0;i<3;i++){
    float a=t*(.8f+i*.4f)+i*2.094f;
    int radius=212-26*i;
    dot(234+cosf(a)*radius,234+sinf(a)*radius,10,ice);
  }
  int x=234+roundf(6*sinf(t)),y=222+roundf(8*cosf(t));
  if(ms%12000<7500)word("M5",x-99,y-63,18,ice);
  else word("AI",x-99,y-63,18,aqua);
  word("OPEN DAY",x-94,y+83,4,red);
}
void setup(){
  Serial.begin(115200);
  auto cfg=M5.config();
  cfg.internal_mic=false;
  cfg.internal_spk=false;
  cfg.internal_imu=false;
  cfg.internal_rtc=false;
  cfg.output_power=false;
  M5.begin(cfg);
  if(W==135)M5.Display.setRotation(2);
  if(W==16)M5.Display.setRotation(0);
  if(W==468)M5.Display.setRotation(1);
  M5.Display.setBrightness(light);
  M5.Display.setSwapBytes(true);
  pixels=(uint16_t*)heap_caps_malloc(W*H*2,W==468?MALLOC_CAP_SPIRAM:MALLOC_CAP_8BIT);
  if(!pixels || M5.getBoard()!=board || M5.Display.width()!=W || M5.Display.height()!=H){
    for(;;){ Serial.printf("OD_CONFIG_ERROR %s board=%d size=%dx%d buf=%d\n",model,(int)M5.getBoard(),M5.Display.width(),M5.Display.height(),!!pixels);delay(5000); }
  }
}
void loop(){
  static uint32_t frames=0, report=0;
  uint32_t start=millis();
  std::fill_n(pixels,W*H,W==16?0:dark);
  if(W==16)matrixArt(start);
  if(W==135)robot(start);
  if(W==468)orbit(start);
  M5.Display.pushImage(0,0,W,H,pixels);
  M5.Display.display();
  ++frames;
  if(start>=report){
    Serial.printf("OPEN_DAY_READY model=%s size=%dx%d frame=%lu ms=%lu\n",model,W,H,(unsigned long)frames,(unsigned long)start);
    report=start+(start<25000?2500:30000);
  }
  delay(max(2, (W==16?70:40)-int(millis()-start)));
}
