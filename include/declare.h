#ifndef DECLARE_H
#define DECLARE_H
#include "config.h"

#ifdef HX711ADC
#include <HX711_ADC.h>
HX711_ADC scale(HX711_SDA, HX711_SCL);  //HX711 ADC init
#endif
#ifdef ADS1232ADC
#include "ADS1232_ADC.h"
ADS1232_ADC scale(SCALE_DOUT, SCALE_SCLK, SCALE_PDWN);  //ADS1232 ADC init
#endif

//去皮封装：
//HX711_ADC 库的 tareNoDelay()/tare() 要等 DATA_SET+1 次转换才计算零点
//（DATA_SET = 库内 config.h 的 SAMPLES 16 + IGN_HIGH 1 + IGN_LOW 1 = 18，
//与 setSamplesInUse() 无关；HX711 默认 10SPS，所以按键去皮要约 1.9s 才生效）。
//零点就是当前的平滑原始值：用 getData() 反推后直接 setTareOffset() 立即生效，
//完成标志改由固件维护，其余调用点逻辑不变。ADS1232 (S3) 仍走库自带实现。
#ifdef HX711ADC
bool b_hx711TareDone = false;
inline void scaleTareNoDelay() {
  long raw = scale.getTareOffset() + (long)lroundf(scale.getData() * scale.getCalFactor());
  scale.setTareOffset(raw);
  b_hx711TareDone = true;
}
inline bool scaleGetTareStatus() {
  bool t = b_hx711TareDone;
  b_hx711TareDone = false;
  return t;
}
inline void scaleTare() {
  scaleTareNoDelay();
}
#else
inline void scaleTareNoDelay() {
  scale.tareNoDelay();
}
inline bool scaleGetTareStatus() {
  return scale.getTareStatus();
}
inline void scaleTare() {
  scale.tare();
}
#endif

#include <AceButton.h>
#include <StopWatch.h>
// #include <BluetoothSerial.h>
// BluetoothSerial SerialBT;
CoffeeData coffeeData;
StopWatch stopWatch;
using namespace ace_button;
ButtonConfig config1;
AceButton buttonSet(&config1);
AceButton buttonPlus(&config1);
AceButton buttonMinus(&config1);
AceButton buttonTare(&config1);
#ifdef FIVE_BUTTON
AceButton buttonPower(&config1);
#endif


#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>
BLEServer *pServer = NULL;
BLECharacteristic *pReadCharacteristic = NULL;
BLECharacteristic *pWriteCharacteristic = NULL;
bool deviceConnected = false;

// The model byte is always 03 for Decent scales
const byte modelByte = 0x03;



#ifdef BUZZER
namespace hds_buzzer {
class Buzzer {
public:
  Buzzer(int buzzerPin) {
    _buzzerPin = buzzerPin;
    pinMode(_buzzerPin, OUTPUT);
  }

  void beep(int times, int duration) {
    _buzzerTimes = times;
    _buzzerDuration = duration;
    _buzzerTimeStamp = millis();
  }

  void off() {
    digitalWrite(BUZZER, LOW);
  }

  void check() {
    if (millis() - _buzzerTimeStamp < _buzzerDuration && b_beep) {
      digitalWrite(BUZZER, HIGH);
      isOn = true;
    } else {
      isOn = false;
      digitalWrite(BUZZER, LOW);
    }
  }
protected:
  bool isOn;

private:
  int _buzzerPin;
  int _buzzerLedPin;
  int _buzzerTimes;
  int _buzzerDuration;
  unsigned long _buzzerTimeStamp;
};
}

using namespace hds_buzzer;
Buzzer buzzer(BUZZER);
#endif



#endif