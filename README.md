# SnakePilot — STM32 智能贪吃蛇

基于 STM32F107VCT6 的嵌入式贪吃蛇游戏，支持单/双人模式、5个关卡、BGM背景音乐、LCD图形渲染、旋钮+按键混合操控。

## 硬件平台

| 项目 | 参数 |
|------|------|
| **主控芯片** | STM32F107VCT6 (Cortex-M3, 72MHz) |
| **开发板** | NUAA_CM3_107 实验开发板 |
| **LCD** | 3.2寸 TFT (ILI9341), 240×320 竖屏 |
| **音频** | DAC Channel 2 + TIM3 DMA 正弦波合成 |
| **输入** | 4×按键 + 旋钮电位器(ADC) |
| **固件库** | STM32F10x StdPeriph V3.5.0 |
| **IDE** | MDK-ARM Keil V5.15+ |

## 项目结构

```
SnakePilot-master/
├── User/
│   ├── Main/
│   │   ├── main.c              # 游戏主逻辑 (约2000行)
│   │   ├── hw_config.c/.h      # GPIO/中断/NVIC 初始化
│   │   ├── stm32f10x_it.c/.h   # 中断服务程序
│   │   ├── stm32f10x_conf.h    # 外设库头文件配置
│   │   ├── DS18B20.c/.h        # 温度传感器驱动 (未使用)
│   │   └── array.h             # 杂项声明
│   ├── Lcd/
│   │   ├── lcd.c/.h            # ILI9341 LCD 驱动
│   │   ├── font.h              # ASCII + 中文点阵字库
│   │   ├── pic.h               # 图片取模数据
│   │   └── NUAA107_32_Driver_IO16.c/.h  # SSD1298 驱动 (备用)
│   └── Timer/
│       └── Timer.c/.h          # TIM1/2/3 定时器
└── Libraries/                  # CMSIS + STM32 标准外设库
```

## 游戏特性

### 操作方式

| 按键 | 游戏中 | 暂停中 |
|------|--------|--------|
| **KEY1** (PD11) | 蛇向左转 | — |
| **KEY2** (PD12) | 蛇向右转 | — |
| **KEY3** (PC13) | 暂停/继续 | 暂停/继续 |
| **KEY4** (PA0) | 无作用 | 退出到主页 |
| **KEY1+KEY2** | 暂停/继续 | 暂停/继续 |
| **旋钮** (PA3) | 2P方向控制 | 菜单选择 |

### 游戏模式

- **1P 单人闯关** — 3条命，5个关卡逐关推进
- **2P 双人对战** — 120秒倒计时，死亡5秒后复活，得分高者胜

### 五个关卡

| 关卡 | 名称 | 特点 | 目标分数 | 时间限制 |
|------|------|------|----------|----------|
| 0 | BASIC | 经典空旷模式 | 3 | 无 |
| 1 | WALL | 墙壁障碍 | 4 | 无 |
| 2 | PORTAL | 传送门 (A↔B) | 4 | 无 |
| 3 | ITEM | 毒食物/奖励食物 | 6 | 无 |
| 4 | TIME | 复杂障碍 + 限时 | 5 | 45秒 |

### 食物类型

- 🟡 **普通食物** (红色) — +1分
- 🟣 **毒食物** (洋红) — -1分，蛇不增长
- 🔵 **奖励食物** (青色) — +2分

### 音频系统

- DAC + TIM3 + DMA 正弦波合成
- 32点波形表，5级音量可调
- 每个关卡独立BGM配乐（8bit风格单声道旋律）
- 吃食物、撞墙、过关等音效反馈

## 编译与烧录

### 环境要求

- Keil MDK-ARM V5.15+
- STM32F10x 标准外设库 V3.5.0
- J-Link 调试器

### 编译步骤

1. 打开 `Project/` 目录下的 Keil 工程
2. 确认已配置头文件路径：`User/Main`, `User/Lcd`, `Libraries/...`
3. 选择 `startup_stm32f10x_cl.s` 启动文件 (Connectivity Line)
4. 编译下载

### IO 引脚映射

```
LCD:
  PE0~PE15  →  DB0~DB15 (16位并口)
  PC6       →  CS
  PD13      →  RS
  PD14      →  WR
  PD15      →  RD
  PB14      →  背光

按键:
  PD11      →  KEY1 (左转/确认)
  PD12      →  KEY2 (右转)
  PC13      →  KEY3 (暂停)
  PA0       →  KEY4 (返回首页)

旋钮:
  PA3       →  ADC1 Channel 3

音频:
  PA5       →  DAC Channel 2

LED:
  PD2       →  LED1 (上)
  PD3       →  LED2 (下)
  PD4       →  LED3 (左)
  PD7       →  LED4 (右)
```

## 项目成员

- 金宇凡
- 刘奕灵

## License

MIT License
