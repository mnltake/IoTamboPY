// ESP32 master example. Connect only SDA/SCL/GND; target independently powered
// at stable 3.3V. Common voltage/open-drain, no driving an unpowered target.
#include <Wire.h>
const uint16_t newID = 124; // edit here
const uint8_t addr = 0x42;
void setup() {
  Serial.begin(115200);
  Wire.begin(); // board-specific default SDA/SCL; change if necessary
  Wire.setClock(100000);
  Serial.println("Press target manual start now (target powered).");
  uint8_t cmd[] = {0xA1, (uint8_t)(newID>>8), (uint8_t)newID, 0};
  cmd[3] = cmd[0]^cmd[1]^cmd[2];
  for (unsigned i=0;i<100;i++) {
    Wire.beginTransmission(addr);
    Wire.write(cmd,4);
    if(Wire.endTransmission()==0) {
      delay(100);
      if(Wire.requestFrom(addr,(uint8_t)4)==4) {
        uint8_t s=Wire.read(),h=Wire.read(),l=Wire.read(),c=Wire.read();
        if((s^h^l)==c) Serial.printf("status=%u, ID=%u\n",s,(h<<8)|l);
        else Serial.println("Bad response checksum");
      } else Serial.println("No response; restart target to verify ID.");
      return;
    }
    delay(50);
  }
  Serial.println("Timeout. Restart target and retry.");
}
void loop(){}
