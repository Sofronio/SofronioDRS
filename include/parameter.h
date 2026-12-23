#ifndef PARAMETER_H
#define PARAMETER_H
//declaration

//ble
unsigned long lastWeightNotifyTime = 0;  // Stores the last time the weight notification was sent
const long weightNotifyInterval = 100;   // Interval at which to send weight notifications (milliseconds)
int i_onWrite_counter = 0;
bool b_requireHeartBeat = true;
bool b_screenFlipped = false;
bool b_timeOnTop = false;
bool b_btnFuncWhileConnected = false;

//
int windowLength = 5;  // default window length
// define circular buffer
float circularBuffer[5];
int bufferIndex = 0;

//constant 常量
//const int sample[] = { 1, 2, 4, 8, 16, 32, 64, 128 };
const int i_margin_top = 8;
const int i_margin_bottom = 8;

int b_beep = 1;

bool b_menu = false;
bool b_debug = false;
bool b_chargingOLED = true;
long t_shutdownFailBle = 0;//for popping up shut down fail due to ble is connected.
bool b_u8g2Sleep = true;
unsigned long t_bootTare = 0;
bool b_bootTare = false;
int i_bootTareDelay = 1000;
int i_tareDelay = 200; //tare delay for button
long t_tareByButton = 0; //tare time stamp used by button to mimic delay
bool b_tareByButton = false;
long t_tareByBle = 0;
bool b_tareByBle = true;
long t_tareStatus = 0;            //tare done time stamp
bool b_gyroEnabled = false;


//varables 变量
uint64_t GPIO_reason = 0;
bool b_usbLinked = false;
int GPIO_power_on_with = -1;

unsigned long t_power_on_button = 0;  // Variable to store the timestamp when the button is pressed
bool b_button_pressed = false;        // Boolean flag to indicate whether the button is currently pressed


float INPUTCOFFEEPOUROVER = 16.0;
float INPUTCOFFEEESPRESSO = 20.0;
float f_batteryCalibrationFactor = 0.66;
String str_welcome = "welcome";
float f_calibration_value;  //称重单元校准值
float f_up_battery;         //开机时电池电压
long t_up_battery;          //开机到现在时间
long t_power_off;           //关机倒计时
bool b_powerOff = false;
#if defined(ACC_MPU6050) || defined(ACC_BMA400)
unsigned long t_power_off_gyro = 0;  //侧放关机倒计时
#endif
long t_button_pressed;      //进入萃取模式的时间点
long t_temp;                //上次更新温度和度数时间
float f_temp_tare = 0;
// int i_sample = 0;       //采样数0-7
// int i_sample_step = 0;  //设置采样数的第几步
int i_icon = 0;  //充电指示电量数字0-6
int i_setContainerWeight = 0;
float f_filtered_temperature = 0;
bool b_ads1115InitFail = true;  //ads1115 not detected flag
bool b_wifiOnBoot = false;
bool b_autoSleep = true;
bool b_quickBoot = false;
unsigned int i_buttonBootDelay = 500;
bool b_showChargingUI = false;


//电子秤参数和计时点
// Enhanced tracking system global variables
static float f_tracking_offset = 0.0;              // Current tracking offset
static float f_tracking_target = 0.0;              // Current tracking target weight
static unsigned long t_last_tracking_update = 0;   // Last tracking update time
static const unsigned long TRACKING_UPDATE_INTERVAL = 1000; // Tracking update interval 5 seconds
static const float TRACKING_THRESHOLD = 0.1;      // Tracking stability threshold
static const int i_STABLE_COUNT_THRESHOLD = 5;     // Stable count threshold
static const float MAX_TRACKING_ADJUSTMENT = 0.5;  // Maximum single adjustment

static unsigned long t_last_status_display = 0;
static const unsigned long STATUS_DISPLAY_INTERVAL = 5000;
static bool b_weight_in_serial = false;

static int i_stable_count = 0;                     // Stable state counter
static bool b_tracking_enabled = true;          // Tracking enable flag
static bool b_tracking_active = false;          // Whether tracking is currently active

// Stable output system global variables
static float f_previous_stable_value = 0.0;        // Previous stable output value
static float f_current_raw_value = 0.0;            // Current raw input value
static float STABLE_OUTPUT_THRESHOLD = 0.1;       // Minimum change to update output
static bool b_stable_output_enabled = true;     // Stable output enable flag
static unsigned long t_last_stable_change = 0;     // Time of last stable change
static float f_driftCompensation = 0.0;  // Continuous temperature drift compensation
static float f_maxDriftCompensation = 0.05;  // Maximum micro-drift range for temperature compensation (g)
// Range: 0.01g to this value will be considered as temperature drift
// Values above this are considered as real weight changes, not drift
//bool b_tempDisablePowerOff = true;

// Stable output candidate tracking (ported from openscale drift settling fix)
static float stableOutputCandidate = 0.0f;
static float stableOutputCandidateInput = 0.0f;
static float stableOutputInput = 0.0f;
static unsigned long stableOutputCandidateSince = 0;
static bool stableOutputSettling = false;

// Drift compensation reference state (ported from openscale scale_drift.h)
const unsigned long WEIGHT_BASE_INTERVAL_MS = 100;
static const float SCALE_QUIET_THRESHOLD = 0.01f;
static const unsigned long SCALE_SETTLING_INTERVAL_MS = 3 * WEIGHT_BASE_INTERVAL_MS;
struct ScaleDriftState {
  float referenceWeight;
  float previousWeight;
  float lastResidual;
  unsigned long lastSample;
  uint8_t quietSamples;
  uint8_t similarSamples;
  bool ready;
};
static ScaleDriftState scaleDriftState = {};

bool b_weight_quick_zero = false;         //Tare后快速显示为0优化
char c_weight[10];                          //咖啡重量显示
char c_brew_ratio[10];                      //粉水比显示
unsigned long t_extraction_begin = 0;       //开始萃取打点
unsigned long t_extraction_first_drop = 0;  //下液第一滴打点
unsigned long t_extraction_last_drop = 0;   //下液结束打点
unsigned long t_ready_to_brew = 0;          //准备好冲煮的时刻(手冲)
int i_extraction_minimium_timer = 7;        //前7秒不判断停止计时

unsigned long t_PowerDog = 0;             //电源5s看门狗
int tareCounter = 0;                      //不稳计数器
const float f_weight_default_coffee = 0;  //默认咖啡粉重量

float aWeight = 0;         //稳定状态比对值（g）
float aWeightDiff = 0.15;  //稳定停止波动值（g）
float atWeight = 0;        //自动归零比对值（g）
float atWeightDiff = 0.3;  //自动归零波动值（g）
float asWeight = 0;        //下液停止比对值（g）
float asWeightDiff = 0.1;  //下液停止波动值（g）
float f_weight_adc = 0.0;  //原始读出值（g）
float f_weight_smooth;
float f_displayedValue;
float f_flow_rate;

float f_weight_before_input;  //按录入按钮之前的第几个读数（重量）

unsigned long t_auto_tare = 0;        //自动归零打点
unsigned long t_auto_stop = 0;        //下液停止打点
unsigned long t_scale_stable = 0;     //稳定状态打点
unsigned long t_time_out = 0;         //超时打点
unsigned long t_last_weight_adc = 0;  //最后一次重量输出打点
unsigned long t_oled_refresh = 0;     //最后一次oled刷新打点
unsigned long t_esp_now_refresh = 0;  //最后一次espnow刷新打点
unsigned long t_flow_rate = 0;        //上次流量计时
int t_extraction_first_drop_num = 0;
int b_power_off = 0;
struct CoffeeData {
  int b_mode;
  int b_running;
  bool b_extraction;
  float f_flow_rate;
  float f_displayedValue;
  float f_weight_dose;
  long t_extraction_begin;
  long t_extraction_first_drop_num;
  long t_extraction_last_drop;
  long t_elapsed;
  long dataFlag;      // Flag to identify the type of data
  int b_power_off;  //if 1 then power off.
};

const int autoTareInterval = 500;       //自动归零检测间隔（毫秒）
const int autoStopInterval = 500;       //下液停止检测间隔（毫秒）
const int scaleStableInterval = 500;    //稳定状态监测间隔（毫秒）
const int timeOutInterval = 30 * 1000;  //超时检测间隔（毫秒）
const int i_oled_print_interval = 0;    //oled刷新间隔（毫秒）
const int i_esp_now_interval = 100;     //espnow刷新间隔（毫秒）
const int i_serial_print_interval = 0;  //称重输出间隔（毫秒）
//flags 模式标识
bool b_extraction = false;  //萃取模式标识
int b_mode = 0;             //0 = pourover; 1 = espresso;


bool b_calibration = false;  //校准标识
bool b_ble_enabled = false;
int i_calibration = 0;       //0 for manual cal, 1 for smart cal

//BLE 标准命令 0x1E / 0x1F
bool b_show_about = false;      //显示设备信息界面（0x1E group=1）
bool b_aboutFromMenu = false;   //设备信息由菜单进入，退出时回到菜单
bool b_suppressTareRelease = false; //菜单选择用的右键按下，其释放不触发去皮
bool b_tarePressTimerRunning = false; //右键按下时计时器是否在运行（长按旋转时要恢复）
bool b_bleResetPending = false; //收到0x1F重启命令，由主循环执行

//语言与菜单开关（EEPROM保存）
int i_language = 0;                     //0=中文, 1=English
int i_samplesInUse = 1;                 //采样数 1/2/4/16（运行时+EEPROM保存）
bool b_containerSubtractEnabled = true; //自动扣除容器重量总开关
bool b_fingerDetectEnabled = false;     //手指检测（去皮键松手后等重量回弹再判断，菜单开关）

//Web UI（菜单手动启动）
bool b_webuiEnabled = false;
bool b_show_logo = false;
unsigned long t_show_logo = 0;
volatile int i_webAction = 0;      //WebAction enum value, consumed by main loop
volatile int i_webActionParam = 0;
bool b_bleInitialized = false;          //BLE协议栈是否已初始化
unsigned long t_heartBeat = 0;          //最后一次BLE心跳时间
unsigned long t_firstConnect = 0;       //本次BLE连接时间

//language helper: runtime 0=中文 / 1=English
inline const char* T(const char* zh, const char* en) {
  return (i_language == 0) ? zh : en;
}

//校准诊断（移植自openscale）
bool b_calibrationInvalid = false;
char c_calibrationStatus[32] = "ok";
float f_lastCalibrationCandidate = 0.0f;
float f_lastCalibrationVerifiedWeight = 0.0f;
long i_lastCalibrationZeroRaw = 0;
long i_lastCalibrationLoadRaw = 0;
long i_lastCalibrationRawDelta = 0;
long i_lastCalibrationSpread = 0;
bool calibrationReturnToMenu = false;

//实际重量校准（USB: calw <g> / BLE: 0x1C）
//用户提供秤上砝码的实际重量，固件根据当前读数换算出新的校准系数并写入EEPROM
bool b_weightCalibrationPending = false;  //挂起标志，由主循环处理
float f_weightCalibrationTarget = 0.0;    //用户提供的实际重量(g)
int i_weightCalibrationSource = 0;        //0=USB串口, 1=BLE

//实际重量校准结果状态码（BLE回应中的status字节）
enum WeightCalibrationResult {
  CALIB_OK = 0,                  //校准成功并已保存
  CALIB_ERR_INVALID_WEIGHT = 1,  //提供的重量无效（<=0或非数字）
  CALIB_ERR_NO_WEIGHT = 2,       //秤上检测不到砝码（读数<5g）
  CALIB_ERR_UNSTABLE = 3,        //读数不稳定，未写入
  CALIB_ERR_OUT_OF_RANGE = 4,    //计算出的校准系数无效
  CALIB_ERR_STORE_FAIL = 5       //EEPROM写入失败
};

//容器重量记录（USB: ctr / BLE: 0x1D）
bool b_containerRecordPending = false;  //挂起标志，由主循环处理
int i_containerRecordSource = 0;        //0=USB串口, 1=BLE

//容器重量记录结果状态码（BLE回应中的status字节）
enum ContainerRecordResult {
  CONTAINER_OK = 0,                //记录成功并已保存
  CONTAINER_ERR_INVALID = 1,       //命令帧无效（长度不足或校验失败）
  CONTAINER_ERR_NO_WEIGHT = 2,     //秤上检测不到容器（读数<1g）
  CONTAINER_ERR_UNSTABLE = 3,      //读数不稳定，未写入
  CONTAINER_ERR_STORE_FAIL = 4     //EEPROM写入失败
};

//bool b_set_sample = false;              //开机菜单 设置采样数
bool b_show_info = false;               //开机菜单 显示信息
bool b_set_container = false;           //开机菜单 设置称豆容器重量
bool b_minus_container = false;         //是否减去称豆容器
bool b_minus_container_button = false;  //是否减去称豆容器
bool b_ready_to_brew = false;           //准备冲煮并计时
bool b_is_charging = false;             //正在充电标识
bool b_ota = false;                     //正在升级
bool b_espnow = false;
//bool b_debug = DEBUG;                                //debug信息显示
#if DEBUG_BATTERY
bool b_debug_battery = false;  //debug电池信息
#endif                           //DEBUG_BATTERY

//电子秤校准参数
int i_button_cal_status = 0;     //校准的不同阶段
int i_cal_weight = 0;            //the weight to select
float f_weight_dose = 0.0;       //咖啡粉重量
float f_weight_container = 0.0;  //咖啡手柄重量

int i_decimal_precision = 1;          //小数精度 0.1g/0.01g
char c_flow_rate[10];                 //流速文字
float f_flow_rate_last_weight = 0.0;  //流速上次记重

char* c_battery = (char*)"0";               //电池字符 0-5有显示 6是充电图标
char* c_batteryTemp = (char*)"0";           //临时暂存电池状态 以便电量显示不跳跃
unsigned long t_battery = 0;                //电池充电循环判断打点
int i_battery = 0;                          //电池充电循环变量
int i_batteryRefreshTareInterval = 30 * 1000;  //Refresh battery every 30 seconds
unsigned long t_batteryRefresh = 0;         //Battery refresh timestamp
float f_batteryVoltage = 0;
unsigned long t_chargeDisableStart = 0;
bool b_chargeDisabled = false;
#ifdef AVR
float f_vref = 4.72;                  //5V pin true reading
float f_true_battery_reading = 4.72;  //需测量usb vcc电压（不一定是usb，可以是电池电压）
float f_adc_battery_reading = 4.72;   //mcu读取的电压
float f_divider_factor = f_true_battery_reading / f_adc_battery_reading * 4.07 / 4.38;
#endif
#if defined(ESP8266) || defined(ESP32) || defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_MBED_RP2040)
float f_vref = 3.3;                                                                     //3.3V pin true reading
float f_true_battery_reading = 4.24;                                                    //需测量usb vcc电压（不一定是usb，可以是电池电压）
float f_adc_battery_reading = 1.99;                                                     //mcu读取的电压
//float f_divider_factor = f_true_battery_reading / f_adc_battery_reading * 4.07 / 4.38;  //for 3.3v board use 2x100k resistor
float f_divider_factor = 0.64;
#endif

int i_display_rotation = 0;  //旋转方向 0 1 2 3 : 0 90 180 270

//EEPROM地址列表
int i_addr_calibration_value = 0;  //EEPROM从0开始记录 校准值以float类型表示 float calibrationValue;
//int i_addr_sample = i_addr_calibration_value + sizeof(f_calibration_value);                              //int sample值
int i_addr_container = i_addr_calibration_value + sizeof(f_calibration_value);  //采样数以float类型表示 float f_weight_container
int i_addr_mode = i_addr_container + sizeof(f_weight_container);                //模式以int类型表示 int b_mode
int INPUTCOFFEEPOUROVER_ADDRESS = i_addr_mode + sizeof(b_mode);
int INPUTCOFFEEESPRESSO_ADDRESS = INPUTCOFFEEPOUROVER_ADDRESS + sizeof(INPUTCOFFEEPOUROVER);
int i_addr_beep = INPUTCOFFEEESPRESSO_ADDRESS + sizeof(INPUTCOFFEEESPRESSO);
int i_addr_welcome = i_addr_beep + sizeof(b_beep);                         //str_welcome
int i_addr_batteryCalibrationFactor = i_addr_welcome + sizeof(str_welcome);  //f_batteryCalibrationFactor
int i_addr_requireHeartBeat = i_addr_batteryCalibrationFactor + sizeof(f_batteryCalibrationFactor);  //b_requireHeartBeat
int i_addr_screenFlipped = i_addr_requireHeartBeat + sizeof(b_requireHeartBeat);                     //b_screenFlipped
int i_addr_timeOnTop = i_addr_screenFlipped + sizeof(b_screenFlipped);                               //b_timeOnTop
int i_addr_btnFuncWhileConnected = i_addr_timeOnTop + sizeof(b_timeOnTop);                           //b_btnFuncWhileConnected
int i_addr_enableWifiOnBoot = i_addr_btnFuncWhileConnected + sizeof(b_btnFuncWhileConnected);        //b_wifiOnBoot
int i_addr_autoSleep = i_addr_enableWifiOnBoot + sizeof(b_wifiOnBoot);
int i_addr_quickBoot = i_addr_autoSleep + sizeof(b_autoSleep);//b_quickBoot
int i_addr_driftCompensation = i_addr_quickBoot + sizeof(b_quickBoot);//f_maxDriftCompensation
//新增地址（追加在末尾，保持旧地址兼容）
int i_addr_language = i_addr_driftCompensation + sizeof(f_maxDriftCompensation);  //int i_language
int i_addr_bleEnabled = i_addr_language + sizeof(i_language);                     //bool b_ble_enabled
int i_addr_containerSubtract = i_addr_bleEnabled + sizeof(b_ble_enabled);         //bool b_containerSubtractEnabled
int i_addr_samplesInUse = i_addr_containerSubtract + sizeof(b_containerSubtractEnabled);  //int i_samplesInUse
int i_addr_settingsVersion = i_addr_samplesInUse + sizeof(i_samplesInUse);        //int 设置版本标记
int i_addr_fingerDetect = i_addr_settingsVersion + sizeof(i_addr_settingsVersion); //bool b_fingerDetectEnabled
#define SETTINGS_VERSION 1


#endif