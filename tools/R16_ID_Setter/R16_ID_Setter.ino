// CH32X035G8U6 + AQM1602Y-NLW-FBW + R16 (PY32F002A).
// WCH Arduino Core; existing LCD hardware I2C PC16/PC17.
// R16 and programmer must share a stable 3.3 V supply and GND.
// R16 batteries REMOVED, J6 service shunt fitted, J5 pin 8 fed 3.3 V.
// PA4 controls an external N-MOSFET (drain = R16 J5 pin 9 NRST).
// R16 sends a normal LoRa frame after each service command; fit antenna.
// No target firmware changes. Hardware tests are required.
#include <Arduino.h>
#include <Wire.h>
#include <stdio.h>

const uint8_t LCD_ADDR = 0x3E;
const uint8_t R16_ADDR = 0x42;  // 7-bit
const uint8_t LCD_RST = PA0;
const uint8_t RESET_GATE = PA4;  // active HIGH, external 2N7002
const uint8_t BTN_UP = PA1, BTN_DOWN = PA2, BTN_OK = PA3;
const uint32_t QUIET_MS = 30000; // avoid interrupting E220/counter processing
const uint32_t REFRESH_MS = 150;
uint32_t readyAt = 0, lastDraw = 0;
uint16_t currentID = 0, proposedID = 0;
bool validCurrent = false, busUsed = false, uncertain = false;
const char *message = "OK: READ";
struct Button {
  explicit Button(uint8_t p): pin(p) {}
  uint8_t pin;
  bool raw = false, stable = false;
  uint32_t edge = 0, started = 0, repeatAt = 0;
  bool longDone = false;
};
Button up{BTN_UP}, down{BTN_DOWN}, ok{BTN_OK};

uint8_t xor3(uint8_t a, uint8_t b, uint8_t c) { return a ^ b ^ c; }
void lcdCmd(uint8_t c) {
  Wire.beginTransmission(LCD_ADDR); Wire.write(0x00); Wire.write(c);
  Wire.endTransmission(); delay(2);
}
void lcdLine(uint8_t row, const char *s) {
  lcdCmd(row ? 0xC0 : 0x80);
  Wire.beginTransmission(LCD_ADDR); Wire.write(0x40);
  bool end = false;
  for (uint8_t i=0; i<16; ++i) {
    if (!end && !*s) end = true;
    Wire.write(end ? (uint8_t)' ' : (uint8_t)*s++);
  }
  Wire.endTransmission();
}
void lcdInit() {
  digitalWrite(LCD_RST, LOW); pinMode(LCD_RST, OUTPUT);
  delay(10); digitalWrite(LCD_RST, HIGH); delay(50);
  const uint8_t init[] = {0x38,0x39,0x14,0x73,0x5E,0x6C};
  for (uint8_t c : init) lcdCmd(c);
  delay(250); lcdCmd(0x38); lcdCmd(0x0C); lcdCmd(0x01); delay(5); lcdCmd(0x06);
}
bool cooling() {
  return busUsed && (int32_t)(readyAt - millis()) > 0;
}
void draw() {
  char a[17], b[17];
  if (validCurrent) snprintf(a,sizeof(a),"ID:%05u>%05u",(unsigned)currentID,(unsigned)proposedID);
  else if (uncertain) snprintf(a,sizeof(a),"ID:????? >%05u",(unsigned)proposedID);
  else snprintf(a,sizeof(a),"ID: -----");
  if (cooling()) {
    unsigned seconds=(unsigned)((readyAt-millis()+999)/1000);
    snprintf(b,sizeof(b),"WAIT %2us %s",seconds,uncertain?"READ":"");
  } else {
    snprintf(b,sizeof(b),"%s",message);
  }
  lcdLine(0,a); lcdLine(1,b);
}
void resetTarget() {
  digitalWrite(RESET_GATE,HIGH); delay(30);
  digitalWrite(RESET_GATE,LOW); delay(500);
}

enum Reply { SUCCESS, SEND_ERROR, SHORT_REPLY, CHECK_ERROR, BAD_REQUEST,
             LOW_VOLTAGE, FLASH_FAIL, BAD_REPLY };
struct Result { Reply result; uint16_t id; };

Result exchange(bool write, uint16_t id) {
  const uint8_t a=write?0xA1:0xA0;
  const uint8_t h=write?(uint8_t)(id>>8):0;
  const uint8_t l=write?(uint8_t)id:0;
  resetTarget();
  // Send one complete command; no address-only scanner and no automatic write retry.
  Wire.beginTransmission(R16_ADDR);
  Wire.write(a); Wire.write(h); Wire.write(l); Wire.write(xor3(a,h,l));
  uint8_t err=Wire.endTransmission(); // STOP required
  if (err) return {SEND_ERROR,0};
  delay(100);
  const uint8_t got=Wire.requestFrom((uint8_t)R16_ADDR,(uint8_t)4);
  if (got!=4 || Wire.available()<4) {
    while (Wire.available()) Wire.read();
    return {SHORT_REPLY,0};
  }
  uint8_t s=Wire.read(), rh=Wire.read(), rl=Wire.read(), c=Wire.read();
  if (xor3(s,rh,rl)!=c) return {CHECK_ERROR,0};
  uint16_t returned=(uint16_t)(((uint16_t)rh<<8)|rl);
  if (returned==0 || returned==65535 || s>3) return {BAD_REPLY,0};
  if (s==1) return {BAD_REQUEST,returned};
  if (s==2) return {LOW_VOLTAGE,returned};
  if (s==3) return {FLASH_FAIL,returned};
  if (write && returned!=id) return {BAD_REPLY,returned};
  return {SUCCESS,returned};
}
const char *errorText(Reply r) {
  switch(r) {
    case SEND_ERROR: return "ERR: NO ACK";
    case SHORT_REPLY: return "ERR: NO REPLY";
    case CHECK_ERROR: return "ERR: XOR";
    case LOW_VOLTAGE: return "ERR: LOW V";
    case FLASH_FAIL: return "ERR: FLASH";
    case BAD_REQUEST: return "ERR: COMMAND";
    default: return "ERR: REPLY";
  }
}
void armCooldown() { readyAt=millis()+QUIET_MS; busUsed=true; }
void readID(bool verify=false,uint16_t expected=0) {
  lcdLine(1,verify?"VERIFY...":"READ...");
  Result r=exchange(false,0);
  armCooldown();
  if(r.result==SUCCESS) {
    currentID=r.id; proposedID=r.id; validCurrent=true;
    uncertain=false;
    message=verify?(r.id==expected?"VERIFIED OK":"ERR: ID DIFF"):"READ OK";
  } else {
    validCurrent=false; uncertain=true; message=errorText(r.result);
  }
  // Keep result visible during the cooldown, before the countdown display.
  lcdLine(1,message); delay(1600);
}
void writeID() {
  if(!validCurrent || uncertain) { message="READ FIRST"; return; }
  if(proposedID==currentID) { message="UNCHANGED"; return; }
  const uint16_t expected=proposedID;
  lcdLine(1,"WRITING...");
  const Result r=exchange(true,expected);
  armCooldown();
  if(r.result!=SUCCESS) {
    validCurrent=false; uncertain=true; message=errorText(r.result);
    lcdLine(1,message); delay(1600); return;
  }
  // Target id_save already validates its Flash record, but read again after reset.
  validCurrent=false; uncertain=true;
  lcdLine(1,"SAVED; VERIFY");
  while(cooling()) {
    uint32_t left=(readyAt-millis()+999)/1000;
    char b[17]; snprintf(b,sizeof(b),"VERIFY IN %02lus",(unsigned long)left);
    delay(200); lcdLine(1,b);
  }
  readID(true,expected);
}
void adjustID(int delta) {
  if(!validCurrent || uncertain) { message="READ FIRST"; return; }
  int32_t n=(int32_t)proposedID+delta;
  if(n<1) n=1;
  if(n>65534) n=65534;
  proposedID=(uint16_t)n; message="HOLD OK:SET";
}
void pollButton(Button &b, int direction) {
  uint32_t now=millis();
  bool v=digitalRead(b.pin)==LOW;
  if(v!=b.raw) { b.raw=v; b.edge=now; }
  if((now-b.edge)>=25 && b.raw!=b.stable) {
    b.stable=b.raw;
    if(b.stable) {
      b.started=now; b.repeatAt=now+600; b.longDone=false;
      if(direction) adjustID(direction);
    } else if(!direction) {
      if(!b.longDone && !cooling()) readID();
      else if(!b.longDone) message="WAIT TARGET";
    }
  }
  if(b.stable && direction && (int32_t)(now-b.repeatAt)>=0) {
    int speed=(now-b.started>=3000)?100:10;
    adjustID(direction*speed); b.repeatAt=now+150;
  }
  if(b.stable && !direction && !b.longDone && now-b.started>=1200) {
    b.longDone=true;
    if(!cooling()) writeID();
    else message="WAIT TARGET";
  }
}
void setup() {
  // Inactive gate, before configuring output.
  digitalWrite(RESET_GATE,LOW); pinMode(RESET_GATE,OUTPUT);
  pinMode(BTN_UP,INPUT_PULLUP); pinMode(BTN_DOWN,INPUT_PULLUP);
  pinMode(BTN_OK,INPUT_PULLUP);
  Wire.begin(); Wire.setClock(100000); lcdInit();
  // Target may be performing its initial measurement/transmission on power-up.
  armCooldown(); draw();
}
void loop() {
  pollButton(up,+1); pollButton(down,-1); pollButton(ok,0);
  if(millis()-lastDraw>=REFRESH_MS) {lastDraw=millis(); draw();}
}
