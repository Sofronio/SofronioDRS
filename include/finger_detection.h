#ifndef FINGER_DETECTION_H
#define FINGER_DETECTION_H

#include <Arduino.h>
#include "parameter.h"

// 手指检测（简化移植自 openscale 的 include/finger_detection.h，只用于去皮键）
//
// 按压按键时手指会把秤体压出一个 +几克的读数峰值，松手后重量回弹。
// 按下时开始采样原始重量，松手后继续采样 500ms 等回弹完成，再根据
//   按压峰值 >= 3g、净变化 <= 2g、回弹比例 >= 85%、按下时长 <= 800ms、总时长 >= 300ms
// 判断这是一次有效按压且手指已离开；只有判定通过才执行去皮（见 buttonTARE_Released()）。
// 称重菜单里的“手指检测”开关控制启用/关闭；关闭时保持原来的松手后固定延时(tareDelay)去皮。

#define FD_TOTAL_SAMPLES 160
#define FD_POST_RELEASE_DURATION 500   // 松手后继续采样时长(ms)，等重量回弹
#define FD_MIN_PEAK 3.0f               // 最小按压峰值(g)
#define FD_MAX_NET 2.0f                // 最大净变化(g)
#define FD_MIN_RECOVERY 0.85f          // 最小回弹比例
#define FD_MAX_PRESS_TIME 800          // 最长按下时长(ms)
#define FD_MIN_TOTAL_TIME 300          // 最短总时长(ms)（按下到采样结束）
#define FD_MIN_SAMPLES 5               // 样本数不足视为快速点击，不执行动作
#define FD_SAMPLE_TIMEOUT 1000         // 超过该时间没有新的 ADC 读数则放弃采样(ms)
#define FD_PRESS_TIMEOUT 2000          // 按下阶段超时(ms)

enum class FingerPhase : uint8_t { Idle, Pressing, Recovering };

struct FingerPressData {
  float startWeight = 0.0f;
  float lastWeight = 0.0f;
  float peakWeight = 0.0f;
  unsigned long pressStartTime = 0;
  unsigned long releaseTime = 0;
  unsigned long lastSampleTime = 0;
  uint8_t sampleCount = 0;
  uint8_t releaseIndex = 0;
  uint8_t peakIndex = 0;
  FingerPhase phase = FingerPhase::Idle;
  bool active = false;
};

FingerPressData fingerTarePress;

inline bool fingerSamplingActive() {
  return fingerTarePress.active;
}

inline void fingerReset() {
  fingerTarePress = FingerPressData();
}

inline void fingerAddSample(FingerPressData &d, float weight) {
  if (d.sampleCount >= FD_TOTAL_SAMPLES) return;
  if (d.sampleCount == 0) {
    d.startWeight = weight;
    d.peakWeight = weight;
    d.peakIndex = 0;
  } else if (weight > d.peakWeight) {
    d.peakWeight = weight;
    d.peakIndex = d.sampleCount;
  }
  d.lastWeight = weight;
  d.sampleCount++;
}

// 按下时调用：开始采样
inline void fingerStartSampling(float currentWeight) {
  FingerPressData &d = fingerTarePress;
  if (d.active) return;  // 上一次还在采样，忽略新的按下
  d = FingerPressData();
  d.phase = FingerPhase::Pressing;
  d.pressStartTime = millis();
  d.lastSampleTime = d.pressStartTime;
  d.releaseIndex = FD_TOTAL_SAMPLES;
  d.active = true;
  fingerAddSample(d, currentWeight);
}

// 松手时调用：进入回弹采样阶段
inline void fingerOnReleased(float currentWeight) {
  FingerPressData &d = fingerTarePress;
  if (!d.active || d.phase != FingerPhase::Pressing) return;
  d.releaseTime = millis();
  d.phase = FingerPhase::Recovering;
  if (d.sampleCount < FD_TOTAL_SAMPLES) {
    d.releaseIndex = d.sampleCount;
    fingerAddSample(d, currentWeight);
  }
}

// 分析本次按压；返回 true 表示判定为有效手指按压
inline bool fingerAnalyze(FingerPressData &d) {
  if (d.sampleCount < FD_MIN_SAMPLES || d.sampleCount <= 3) {
    Serial.print(F("FingerDetect: too few samples="));
    Serial.println(d.sampleCount);
    return false;
  }
  int releaseIdx = d.releaseIndex < d.sampleCount ? d.releaseIndex : d.sampleCount - 1;
  unsigned long pressEnd = releaseIdx < d.sampleCount ? d.releaseTime : d.lastSampleTime;
  unsigned long finalTime = (releaseIdx == d.sampleCount - 1) ? d.releaseTime : d.lastSampleTime;
  unsigned long pressDuration = pressEnd - d.pressStartTime;
  unsigned long totalDuration = finalTime - d.pressStartTime;
  float peakChange = d.peakWeight - d.startWeight;
  float netChange = d.lastWeight - d.startWeight;
  float recoveryRatio = 0.0f;
  if (peakChange > 0.1f) recoveryRatio = (d.peakWeight - d.lastWeight) / peakChange;
  bool ok = peakChange >= FD_MIN_PEAK && fabsf(netChange) <= FD_MAX_NET &&
            recoveryRatio >= FD_MIN_RECOVERY && pressDuration <= FD_MAX_PRESS_TIME &&
            totalDuration >= FD_MIN_TOTAL_TIME;
  Serial.print(F("FingerDetect: samples="));
  Serial.print(d.sampleCount);
  Serial.print(F(" peak="));
  Serial.print(peakChange, 2);
  Serial.print(F(" net="));
  Serial.print(netChange, 2);
  Serial.print(F(" recovery="));
  Serial.print(recoveryRatio * 100.0f, 0);
  Serial.print(F("% press="));
  Serial.print(pressDuration);
  Serial.print(F("ms total="));
  Serial.print(totalDuration);
  Serial.print(F("ms -> "));
  Serial.println(ok ? F("FINGER PRESS") : F("REJECT"));
  return ok;
}

// 每次拿到新的 ADC 读数时调用（pureScale/espressoScale/pourOverScale）。
// 返回 true 表示本次按压分析完成且判定为有效手指按压，调用方应执行去皮动作。
inline bool fingerUpdateSampling(float currentWeight) {
  FingerPressData &d = fingerTarePress;
  if (!d.active) return false;
  unsigned long now = millis();
  if (d.phase == FingerPhase::Idle || now - d.lastSampleTime > FD_SAMPLE_TIMEOUT) {
    fingerReset();
    return false;
  }
  if (d.phase == FingerPhase::Pressing) {
    if (now - d.pressStartTime > FD_PRESS_TIMEOUT) {  // 长按/卡住：放弃
      fingerReset();
      return false;
    }
  } else if (d.phase == FingerPhase::Recovering) {
    if (now - d.releaseTime > FD_POST_RELEASE_DURATION) {
      bool ok = fingerAnalyze(d);
      fingerReset();
      return ok;
    }
  }
  if (d.sampleCount < FD_TOTAL_SAMPLES) {
    fingerAddSample(d, currentWeight);
    d.lastSampleTime = now;
  } else {
    fingerReset();
  }
  return false;
}

#endif  // FINGER_DETECTION_H
