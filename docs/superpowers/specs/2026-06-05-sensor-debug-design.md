# 传感器调试模式设计

## 概述

在 GoodNight 固件中新增调试模式，在 M5Stick S3 屏幕上实时显示所有传感器数据。用于在编写睡眠检测逻辑之前，确认所有传感器硬件连接正常、工作正常。

## 传感器清单

| 传感器 | 型号 | 接口 | 引脚 | I2C 地址 |
|--------|------|------|------|----------|
| 温湿度 | SHT30 | I2C（Grove Hub） | G32 SDA, G33 SCL | 0x44 |
| 气压 | QMP6988 | I2C（Grove Hub） | G32 SDA, G33 SCL | 0x70 |
| 光照 | M5Stack Unit Light（模拟） | Grove Hub 模拟口 | G26 或 G36（代码扫描确定） | — |
| 压力 #1 | FSR402 + 47K 分压电阻 | 模拟 | G0 | — |
| 压力 #2 | FSR402 + 47K 分压电阻 | 模拟 | G1 | — |
| IMU | 内置（BMI270 或 MPU6886） | 内部 I2C | — | — |

## 界面设计

4 页布局，小屏幕适配。

- **第 1 页 — 环境：** 温度、湿度、气压、光照电压
- **第 2 页 — 压力：** FSR1/FSR2 原始 ADC 值和换算电压
- **第 3 页 — IMU：** 加速度 X/Y/Z、合量、噪声底
- **第 4 页 — 诊断：** I2C 总线扫描结果、所有传感器状态（OK/FAIL）

交互方式：

| 按键 | 功能 |
|------|------|
| G11（主按钮）短按 | 翻到下一页（1→2→3→4→1） |
| G12（侧边按钮）长按 3 秒 | 进入调试模式 |
| G12（侧边按钮）短按 | 退出调试模式 |
| 自动 | 每 500ms 刷新当前页数据 |

## 架构

### 新增文件

- `sensor_debug.h` / `sensor_debug.cpp` — 调试模式状态机、传感器读取、屏幕渲染。独立的调试模块，拥有全部调试显示逻辑。
- `sensor_env.h` / `sensor_env.cpp` — SHT30 + QMP6988 封装。可在调试模式之外复用，供后续正常监测使用。

### 修改文件

- `config.h` — 添加引脚宏定义（`FSR1_PIN G0`、`FSR2_PIN G1`、`LIGHT_ADC_PINS {G26, G36}`）、I2C 地址
- `sleep_monitor.ino` — 添加 `SYS_DEBUG_MODE` 状态。在任意状态下长按 G12（3 秒）进入调试模式；在调试模式下短按 G12 退出。

### 状态机

```
SYS_IDLE --[G12 长按3秒]--> SYS_DEBUG_MODE --[G12 短按]--> SYS_IDLE
```

SYS_DEBUG_MODE 内部由 sensor_debug.loop() 处理翻页、读取和屏幕刷新。

### 库依赖

M5Unified 已覆盖所有 I2C/ADC/LCD 需求。无需额外依赖。

## 调试模块设计

```
class SensorDebug {
    int currentPage;           // 0-3
    unsigned long lastRefresh;
    EnvSensor env;             // SHT30 + QMP6988
    int lightPin;              // 扫描确定的光照 ADC 引脚

    void begin();              // 初始化所有传感器, 扫描 I2C, 确定光照引脚
    void loop();               // 处理按键, 刷新显示
    void readAll();            // 采集全部传感器
    void drawPage(int page);   // 渲染当前页
    int scanLightPin();        // 逐个尝试候选 ADC 引脚, 选有信号的那个
};
```

传感器故障 → 显示 "FAIL" 替代数值。正常传感器显示实时数据。
