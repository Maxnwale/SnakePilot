#include "stm32f10x.h"
#include "hw_config.h"
#include "lcd.h"

#define GRID_COLS       15
#define GRID_ROWS       20
#define CELL_SIZE       12
#define BOARD_X         30
#define BOARD_Y         72
#define MAX_SNAKE_LEN   (GRID_COLS * GRID_ROWS)
#define LEVEL_COUNT     5
#define MUSIC_TICK_MS   5
#define MUSIC_COUNT(a)  ((u8)(sizeof(a) / sizeof((a)[0])))

#define NOTE_REST       0
#define NOTE_C3         131
#define NOTE_CS3        139
#define NOTE_D3         147
#define NOTE_DS3        156
#define NOTE_E3         165
#define NOTE_F3         175
#define NOTE_FS3        185
#define NOTE_G3         196
#define NOTE_GS3        208
#define NOTE_A3         220
#define NOTE_AS3        233
#define NOTE_B3         247
#define NOTE_C4         262
#define NOTE_CS4        277
#define NOTE_D4         294
#define NOTE_DS4        311
#define NOTE_E4         330
#define NOTE_F4         349
#define NOTE_FS4        370
#define NOTE_G4         392
#define NOTE_GS4        415
#define NOTE_A4         440
#define NOTE_AS4        466
#define NOTE_B4         494
#define NOTE_C5         523
#define NOTE_CS5        554
#define NOTE_D5         587
#define NOTE_DS5        622
#define NOTE_E5         659
#define NOTE_F5         698
#define NOTE_FS5        740
#define NOTE_G5         784
#define NOTE_GS5        831
#define NOTE_A5         880
#define NOTE_AS5        932
#define NOTE_B5         988
#define NOTE_C6         1047
#define NOTE_CS6        1109
#define NOTE_D6         1175
#define NOTE_DS6        1245
#define NOTE_E6         1319
#define NOTE_F6         1397
#define NOTE_FS6        1480
#define NOTE_G6         1568
#define NOTE_A6         1760

#define KEY_UP_MASK     0x01
#define KEY_DOWN_MASK   0x02
#define KEY_LEFT_MASK   0x04
#define KEY_RIGHT_MASK  0x08
#define KEY_PAUSE_MASK  (KEY_UP_MASK | KEY_DOWN_MASK)

#define KNOB_LEFT_EVENT   1
#define KNOB_RIGHT_EVENT  2
#define KNOB_LOW_TH       1400
#define KNOB_HIGH_TH      2700
#define KNOB_CENTER_LOW   1700
#define KNOB_CENTER_HIGH  2400
#define KNOB_TURN_DELTA   420
#define VOLUME_MAX        5
#define VOLUME_DEFAULT    4
#define AUDIO_WAVE_POINTS 32
#define AUDIO_DAC_CENTER  2047
#define AUDIO_DAC_DHR12R2 ((u32)0x40007414)

#define FOOD_NORMAL     0
#define FOOD_POISON     1
#define FOOD_BONUS      2

#define STEP_ALIVE      1
#define STEP_DEAD       2
#define STEP_LEVEL_DONE 3

#define HOME_NAVY       0x000C
#define HOME_BLUE       0x01D1
#define HOME_PANEL      0x1084
#define HOME_TEAL       0x05B8
#define HOME_GOLD       0xFD20

#define KNOB_LEVEL_STEP (4096 / LEVEL_COUNT)

typedef enum {
    DIR_UP = 0,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} SnakeDir;

typedef struct {
    u16 freq;
    u16 ms;
} MusicNote;

typedef struct {
    const MusicNote *notes;
    u8 count;
} LevelMusic;

static const MusicNote music_level1[] = {
    {NOTE_C4, 260}, {NOTE_E4, 180}, {NOTE_G4, 260}, {NOTE_C5, 380},
    {NOTE_B4, 180}, {NOTE_G4, 220}, {NOTE_A4, 340}, {NOTE_REST, 70},
    {NOTE_D4, 240}, {NOTE_F4, 180}, {NOTE_A4, 260}, {NOTE_D5, 360},
    {NOTE_C5, 180}, {NOTE_A4, 220}, {NOTE_B4, 340}, {NOTE_REST, 70},
    {NOTE_E4, 240}, {NOTE_G4, 180}, {NOTE_C5, 300}, {NOTE_E5, 400},
    {NOTE_D5, 180}, {NOTE_C5, 220}, {NOTE_A4, 320}, {NOTE_REST, 80},
    {NOTE_F4, 220}, {NOTE_A4, 160}, {NOTE_D5, 300}, {NOTE_C5, 220},
    {NOTE_B4, 200}, {NOTE_G4, 220}, {NOTE_C5, 520}, {NOTE_REST, 120}
};

static const MusicNote music_level2[] = {
    {NOTE_D3, 520}, {NOTE_A3, 260}, {NOTE_D4, 520}, {NOTE_F4, 280},
    {NOTE_E4, 260}, {NOTE_C4, 360}, {NOTE_REST, 110},
    {NOTE_AS3, 460}, {NOTE_F4, 260}, {NOTE_AS4, 420}, {NOTE_A4, 220},
    {NOTE_G4, 340}, {NOTE_D4, 380}, {NOTE_REST, 100},
    {NOTE_C4, 360}, {NOTE_G3, 240}, {NOTE_C4, 260}, {NOTE_E4, 360},
    {NOTE_F4, 220}, {NOTE_E4, 260}, {NOTE_D4, 520}, {NOTE_REST, 120},
    {NOTE_D3, 240}, {NOTE_REST, 60}, {NOTE_D3, 240}, {NOTE_A3, 360},
    {NOTE_C4, 260}, {NOTE_F4, 360}, {NOTE_D4, 640}, {NOTE_REST, 160}
};

static const MusicNote music_level3[] = {
    {NOTE_E4, 360}, {NOTE_B4, 260}, {NOTE_FS5, 540}, {NOTE_REST, 80},
    {NOTE_G5, 180}, {NOTE_FS5, 180}, {NOTE_E5, 380}, {NOTE_B4, 300},
    {NOTE_CS4, 340}, {NOTE_GS4, 260}, {NOTE_DS5, 520}, {NOTE_REST, 90},
    {NOTE_E5, 180}, {NOTE_DS5, 180}, {NOTE_CS5, 360}, {NOTE_GS4, 320},
    {NOTE_A3, 320}, {NOTE_E4, 240}, {NOTE_B4, 480}, {NOTE_CS5, 220},
    {NOTE_E5, 300}, {NOTE_FS5, 520}, {NOTE_REST, 120},
    {NOTE_B3, 300}, {NOTE_FS4, 220}, {NOTE_CS5, 420}, {NOTE_B4, 240},
    {NOTE_GS4, 300}, {NOTE_E4, 620}, {NOTE_REST, 160}
};

static const MusicNote music_level4[] = {
    {NOTE_A3, 180}, {NOTE_REST, 40}, {NOTE_E4, 180}, {NOTE_A4, 220},
    {NOTE_C5, 180}, {NOTE_E5, 260}, {NOTE_D5, 140}, {NOTE_C5, 300},
    {NOTE_REST, 70},
    {NOTE_GS3, 180}, {NOTE_REST, 40}, {NOTE_E4, 180}, {NOTE_GS4, 220},
    {NOTE_B4, 180}, {NOTE_E5, 260}, {NOTE_D5, 140}, {NOTE_B4, 300},
    {NOTE_REST, 70},
    {NOTE_F3, 160}, {NOTE_C4, 160}, {NOTE_F4, 220}, {NOTE_A4, 180},
    {NOTE_C5, 300}, {NOTE_AS4, 150}, {NOTE_A4, 260}, {NOTE_REST, 60},
    {NOTE_E4, 160}, {NOTE_GS4, 160}, {NOTE_B4, 220}, {NOTE_E5, 340},
    {NOTE_GS5, 180}, {NOTE_E5, 180}, {NOTE_C5, 520}, {NOTE_REST, 130}
};

static const MusicNote music_level5[] = {
    {NOTE_C3, 180}, {NOTE_REST, 45}, {NOTE_C3, 180}, {NOTE_REST, 80},
    {NOTE_G3, 360}, {NOTE_DS4, 520}, {NOTE_D4, 260}, {NOTE_C4, 620},
    {NOTE_REST, 130},
    {NOTE_C3, 150}, {NOTE_REST, 40}, {NOTE_C3, 150}, {NOTE_REST, 60},
    {NOTE_G3, 300}, {NOTE_F4, 420}, {NOTE_DS4, 260}, {NOTE_D4, 620},
    {NOTE_REST, 110},
    {NOTE_C3, 130}, {NOTE_REST, 35}, {NOTE_C3, 130}, {NOTE_G3, 240},
    {NOTE_C4, 240}, {NOTE_G4, 480}, {NOTE_FS4, 180}, {NOTE_F4, 360},
    {NOTE_DS4, 300}, {NOTE_C4, 660}, {NOTE_REST, 140},
    {NOTE_C5, 180}, {NOTE_B4, 150}, {NOTE_AS4, 240}, {NOTE_G4, 320},
    {NOTE_DS5, 340}, {NOTE_D5, 300}, {NOTE_C5, 760}, {NOTE_REST, 180}
};

static const MusicNote music_home[] = {
    {NOTE_E3, 760}, {NOTE_REST, 110}, {NOTE_B3, 520}, {NOTE_E4, 760},
    {NOTE_G4, 900}, {NOTE_FS4, 420}, {NOTE_D4, 700}, {NOTE_REST, 180},
    {NOTE_C4, 640}, {NOTE_G3, 520}, {NOTE_B3, 680}, {NOTE_E4, 980},
    {NOTE_REST, 220},
    {NOTE_A3, 700}, {NOTE_E4, 420}, {NOTE_C5, 820}, {NOTE_B4, 360},
    {NOTE_G4, 780}, {NOTE_FS4, 420}, {NOTE_E4, 980}, {NOTE_REST, 220},
    {NOTE_D4, 620}, {NOTE_A3, 460}, {NOTE_D5, 760}, {NOTE_C5, 420},
    {NOTE_B4, 920}, {NOTE_G4, 520}, {NOTE_E4, 1120}, {NOTE_REST, 260}
};

static const LevelMusic level_music[LEVEL_COUNT] = {
    {music_level1, MUSIC_COUNT(music_level1)},
    {music_level2, MUSIC_COUNT(music_level2)},
    {music_level3, MUSIC_COUNT(music_level3)},
    {music_level4, MUSIC_COUNT(music_level4)},
    {music_level5, MUSIC_COUNT(music_level5)}
};

static const u16 audio_sine_base[AUDIO_WAVE_POINTS] = {
    2047, 2447, 2831, 3185, 3498, 3750, 3939, 4056,
    4095, 4056, 3939, 3750, 3495, 3185, 2831, 2447,
    2047, 1647, 1263, 909, 599, 344, 155, 38,
    0, 38, 155, 344, 599, 909, 1263, 1647
};

static u16 audio_sine_buffer[AUDIO_WAVE_POINTS];

static const char level_map[LEVEL_COUNT][GRID_ROWS][GRID_COLS + 1] = {
    {
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "..............."
    },
    {
        "...............",
        "...............",
        "....#####......",
        "...............",
        "...............",
        "...#.......#...",
        "...#.......#...",
        "...#.......#...",
        "...............",
        "...............",
        "...............",
        "...............",
        "......#####....",
        "...............",
        "...............",
        "..###.....###..",
        "...............",
        "...............",
        "...............",
        "..............."
    },
    {
        "...............",
        "..A............",
        "...............",
        ".....####......",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        "......####.....",
        "...............",
        "...............",
        "...............",
        "............B..",
        "...............",
        "..............."
    },
    {
        "...............",
        "...............",
        "...###.........",
        "...............",
        "...............",
        "...............",
        "...........###.",
        "...............",
        "...............",
        "...............",
        "...............",
        "...............",
        ".###...........",
        "...............",
        "...............",
        "...............",
        ".........###...",
        "...............",
        "...............",
        "..............."
    },
    {
        "...............",
        ".###.....###...",
        "...............",
        "...............",
        ".....###.......",
        "...............",
        "...............",
        "...#.......#...",
        "...#.......#...",
        "...............",
        "...............",
        "...#.......#...",
        "...#.......#...",
        "...............",
        ".......###.....",
        "...............",
        "...............",
        "...###.....###.",
        "...............",
        "..............."
    }
};

static const u8 level_target[LEVEL_COUNT] = {3, 4, 4, 6, 5};
static const u8 level_time_limit[LEVEL_COUNT] = {0, 0, 0, 0, 45};
static const char *level_name[LEVEL_COUNT] = {
    "BASIC",
    "WALL",
    "PORTAL",
    "ITEM",
    "TIME"
};

static const u16 home_author_glyphs[5][16] = {
    {
        0x0880, 0x1980, 0x11FC, 0x3380, 0x3280, 0x7480, 0x50F8, 0x1080,
        0x1080, 0x10FC, 0x1080, 0x1080, 0x1080, 0x0080, 0x0000, 0x0000
    },
    {
        0x0300, 0x0308, 0x1FD8, 0x0330, 0x0360, 0x7FFC, 0x0300, 0x0FF0,
        0x1810, 0x6FF0, 0x0810, 0x0810, 0x0FF0, 0x0000, 0x0000, 0x0000
    },
    // �� 1 ���֣�"��"
    {
        0x0021, 0x0021, 0x0122, 0x7922, 0x4924, 0x4928, 0x4930, 0x49E0,
        0x4930, 0x4928, 0x4924, 0x7922, 0x0122, 0x0021, 0x0021, 0x0000
    },
    // �� 2 ���֣�"��"
    {
        0x1010, 0x1061, 0x1382, 0x1004, 0x1018, 0x1FE0, 0x9000, 0x7002,
        0x1001, 0x1FFE, 0x1000, 0x1200, 0x1180, 0x1070, 0x1000, 0x0000
    },
    // �� 3 ���֣�"��"
    {
        0x0000, 0x3FF0, 0x2020, 0x2020, 0x3FF0, 0x0000, 0x0008, 0x3FC8,
        0x2048, 0x6848, 0xA648, 0x204A, 0x2149, 0x3F42, 0x007C, 0x0000
    }
};
static const u16 splash_glyphs[8][16] = {
    {0x0001,0x0001,0x8002,0x4004,0x2008,0x1010,0xE82F,0x06C1,
     0x0001,0xF83F,0x0001,0x1011,0x1009,0x2009,0xFEFF,0x0000},
    {0x0002,0x0001,0xFE7F,0x0240,0x0480,0xF83F,0x0001,0x0001,
     0x0001,0xFEFF,0x0001,0x0001,0x0001,0x0001,0x0005,0x0002},
    {0x0000,0xE00F,0x2008,0x2008,0x2008,0x200A,0x2009,0xA008,
     0xA008,0x2008,0x2010,0x2210,0x2220,0x2220,0x1E40,0x0080},
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
     0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
     0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    {0x0410,0x0408,0x0408,0xA4FF,0x2402,0x2442,0x2422,0x2414,
     0x2414,0x2408,0x2408,0x2414,0x0424,0x0442,0x1482,0x0008},
    {0x0002,0x0001,0xFC7F,0x4004,0x5024,0x4844,0x4489,0x8010,
     0x0001,0x0001,0xFEFF,0x8002,0x4004,0x2008,0x1830,0xC006},
    {0x0000,0xF83F,0x0800,0x0800,0xF81F,0x0800,0x0800,0xF83F,
     0x0001,0x1011,0x1011,0xA022,0x4004,0x2008,0x1830,0xC006}
};


// ��������ߵ�ר���ṹ��
typedef struct {
    u8 x[MAX_SNAKE_LEN];
    u8 y[MAX_SNAKE_LEN];
    u16 len;
    SnakeDir dir;
    SnakeDir next_dir;
    u16 score;
    u8 is_dead;          // 0:���, 1:����
    u16 respawn_timer;   // �����ʱ (��λ:����)
    u16 body_color;      // ������ɫ
} PlayerSnake;

PlayerSnake players[2];  // players[0]�ǰ������, players[1]����ť���
u8 game_mode = 1;        // 1: ���˴���, 2: ˫�˶�ս
u16 match_timer_s = 120; // ˫��ģʽ2����ȫ�ֵ���ʱ
static u8 food_x;
static u8 food_y;
static u8 food_type;
static u16 score;
static u16 high_score;
static u8 lives;
static u8 level_index;
static u8 level_score;
static u8 time_left;
static u16 time_acc_ms;
static const MusicNote *music_notes;
static u8 music_count;
static u8 music_index;
static u16 music_left_ms;
static u16 music_gap_ms;
static u16 music_freq;
static u8 audio_playing;
static u8 audio_wave_volume = 0xff;
static u32 rng_state = 0x13572468;
static u8 key_last_raw;
static u8 key_stable;
static u8 key_stable_count;
static u8 key_press_latch;
static u8 knob_event_latch;
static u8 knob_adc_channel = ADC_Channel_3;
static u16 knob_last_value;
//static u8 sound_volume = VOLUME_DEFAULT;
static u8 sound_volume = 0;
static u8 paused;
static u8 pause_lock;
static u8 exit_to_home;
static u8 start_level;
static const char *status_msg = "READY";

static u16 Snake_Rand(u16 max)
{
    rng_state = rng_state * 1664525u + 1013904223u;
    return (u16)((rng_state >> 16) % max);
}

static u8 Snake_KeyReadRaw(void)
{
    u8 keys = 0;

    if (GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_11) == 0) keys |= KEY_UP_MASK;
    if (GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_12) == 0) keys |= KEY_DOWN_MASK;
    if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13) == 0) keys |= KEY_LEFT_MASK;
    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0)  keys |= KEY_RIGHT_MASK;

    return keys;
}

static void Snake_KeyReset(void)
{
    key_last_raw = Snake_KeyReadRaw();
    key_stable = key_last_raw;
    key_stable_count = 0;
    key_press_latch = 0;
    pause_lock = 0;
}

static void Snake_KeyScan(void)
{
    u8 raw = Snake_KeyReadRaw();

    if (raw == key_last_raw) {
        if (key_stable_count < 3) {
            key_stable_count++;
        }
    } else {
        key_last_raw = raw;
        key_stable_count = 0;
    }

    if (key_stable_count >= 2 && raw != key_stable) {
        u8 newly_pressed = (u8)(raw & (u8)(~key_stable));
        key_stable = raw;
        key_press_latch |= newly_pressed;
    }
}

static void Snake_ADCConfiguration(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef ADC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO |
                           RCC_APB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    ADC_DeInit(ADC1);
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    ADC_Cmd(ADC1, ENABLE);
    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1)) {
    }
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1)) {
    }
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}

static u16 Snake_ReadAdcChannel(u8 channel)
{
    u8 i;
    u32 sum = 0;

    for (i = 0; i < 4; i++) {
        ADC_RegularChannelConfig(ADC1, channel, 1,
                                 ADC_SampleTime_239Cycles5);
        ADC_SoftwareStartConvCmd(ADC1, ENABLE);
        while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET) {
        }
        sum += ADC_GetConversionValue(ADC1);
    }

    return (u16)(sum / 4);
}

static u16 Snake_KnobRead(void)
{
    return Snake_ReadAdcChannel(knob_adc_channel);
}

static u8 Snake_KnobLevel(void)
{
    u8 lv = (u8)(Snake_KnobRead() / KNOB_LEVEL_STEP);

    if (lv >= LEVEL_COUNT) {
        lv = LEVEL_COUNT - 1;
    }

    return lv;
}

static void Snake_KnobReset(void)
{
    knob_last_value = Snake_KnobRead();
    knob_event_latch = 0;
}

static void Snake_KnobScan(void)
{
    u16 value = Snake_KnobRead();

    if ((u16)(value + KNOB_TURN_DELTA) < knob_last_value) {
        knob_event_latch = KNOB_LEFT_EVENT;
        knob_last_value = value;
    } else if (value > (u16)(knob_last_value + KNOB_TURN_DELTA)) {
        knob_event_latch = KNOB_RIGHT_EVENT;
        knob_last_value = value;
    }
}

static u8 Snake_KnobPopEvent(void)
{
    u8 event = knob_event_latch;

    knob_event_latch = 0;
    return event;
}

static void Snake_AudioUpdateWave(void)
{
    u8 i;
    s32 delta;
    u16 value;

    if (audio_wave_volume == sound_volume) {
        return;
    }

    for (i = 0; i < AUDIO_WAVE_POINTS; i++) {
        delta = (s32)audio_sine_base[i] - AUDIO_DAC_CENTER;
        value = (u16)(AUDIO_DAC_CENTER +
                      (delta * sound_volume) / VOLUME_MAX);
        audio_sine_buffer[i] = value;
    }

    audio_wave_volume = sound_volume;
}

static void Snake_AudioStop(void)
{
    TIM_Cmd(TIM3, DISABLE);
    DAC_SetChannel2Data(DAC_Align_12b_R, AUDIO_DAC_CENTER);
    audio_playing = 0;
}

static void Snake_AudioSet(u16 freq)
{
    u32 period;

    if (freq == NOTE_REST || freq == 0 || sound_volume == 0) {
        Snake_AudioStop();
        return;
    }

    Snake_AudioUpdateWave();

    period = (SystemCoreClock / (AUDIO_WAVE_POINTS * (u32)freq));
    if (period < 2) {
        period = 2;
    }

    TIM_Cmd(TIM3, DISABLE);
    TIM_SetAutoreload(TIM3, (u16)(period - 1));
    TIM_SetCounter(TIM3, 0);
    TIM_Cmd(TIM3, ENABLE);
    audio_playing = 1;
}

static void Snake_AudioInit(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    GPIO_InitTypeDef GPIO_InitStructure;
    DAC_InitTypeDef DAC_InitStructure;
    DMA_InitTypeDef DMA_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC | RCC_APB1Periph_TIM3, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    Snake_AudioUpdateWave();

    DMA_DeInit(DMA2_Channel4);
    DMA_InitStructure.DMA_PeripheralBaseAddr = AUDIO_DAC_DHR12R2;
    DMA_InitStructure.DMA_MemoryBaseAddr = (u32)audio_sine_buffer;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_BufferSize = AUDIO_WAVE_POINTS;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA2_Channel4, &DMA_InitStructure);
    DMA_Cmd(DMA2_Channel4, ENABLE);

    DAC_DeInit();
    DAC_InitStructure.DAC_Trigger = DAC_Trigger_T3_TRGO;
    DAC_InitStructure.DAC_WaveGeneration = DAC_WaveGeneration_None;
    DAC_InitStructure.DAC_LFSRUnmask_TriangleAmplitude = DAC_LFSRUnmask_Bit0;
    DAC_InitStructure.DAC_OutputBuffer = DAC_OutputBuffer_Disable;
    DAC_Init(DAC_Channel_2, &DAC_InitStructure);
    DAC_Cmd(DAC_Channel_2, ENABLE);
    DAC_DMACmd(DAC_Channel_2, ENABLE);
    DAC_SetChannel2Data(DAC_Align_12b_R, AUDIO_DAC_CENTER);

    TIM_DeInit(TIM3);
    TIM_InternalClockConfig(TIM3);

    TIM_TimeBaseStructure.TIM_Period = 1000 - 1;
    TIM_TimeBaseStructure.TIM_Prescaler = 0;
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);
    TIM_ARRPreloadConfig(TIM3, ENABLE);
    TIM_SelectOutputTrigger(TIM3, TIM_TRGOSource_Update);

    Snake_AudioStop();
}

static void Snake_PlayTone(u16 freq, u16 ms)
{
    u16 saved_freq = music_freq;

    if (ms == 0 || sound_volume == 0) {
        return;
    }

    Snake_AudioUpdateWave();
    Snake_AudioSet(freq);
    Delay_ms(ms);
    Snake_AudioSet(saved_freq);
}

static void Snake_MusicSelect(const MusicNote *notes, u8 count)
{
    music_notes = notes;
    music_count = count;
    music_index = 0;
    music_left_ms = 0;
    music_gap_ms = 0;
    music_freq = NOTE_REST;
    Snake_AudioStop();
}

static void Snake_MusicSetLevel(u8 lv)
{
    if (lv >= LEVEL_COUNT) {
        lv = LEVEL_COUNT - 1;
    }

    Snake_MusicSelect(level_music[lv].notes, level_music[lv].count);
}

static void Snake_MusicLoadNextNote(void)
{
    if (music_notes == 0 || music_count == 0) {
        music_freq = NOTE_REST;
        music_left_ms = 80;
        music_gap_ms = 0;
        Snake_AudioStop();
        return;
    }

    music_freq = music_notes[music_index].freq;
    music_left_ms = music_notes[music_index].ms;
    music_gap_ms = 0;
    if (music_freq != NOTE_REST) {
        music_gap_ms = (music_left_ms >= 300) ? 24 : 10;
    }
    Snake_AudioSet(music_freq);
    music_index++;
    if (music_index >= music_count) {
        music_index = 0;
    }

    if (music_left_ms == 0) {
        music_left_ms = MUSIC_TICK_MS;
    }
}

static void Snake_MusicTick(u16 ms)
{
    u16 chunk;

    while (ms > 0) {
        if (music_left_ms == 0) {
            Snake_MusicLoadNextNote();
        }

        chunk = ms;
        if (chunk > music_left_ms) {
            chunk = music_left_ms;
        }

        if (music_gap_ms != 0 && music_left_ms <= music_gap_ms) {
            Snake_AudioStop();
        }
        Delay_ms(chunk);
        music_left_ms = (u16)(music_left_ms - chunk);
        ms = (u16)(ms - chunk);
    }
}

static void Snake_Beep(u16 ms)
{
    Snake_PlayTone(NOTE_C6, ms);
}

static void Snake_BeepLevel(void)
{
    Snake_PlayTone(NOTE_G5, 90);
    Snake_PlayTone(NOTE_C6, 140);
}

static void Snake_ShowText(u16 x, u16 y, u8 size, const char *text,
                           u16 fc, u16 bc, u8 mode)
{
    POINT_COLOR = fc;
    BACK_COLOR = bc;
    LCD_ShowString(x, y, size, (u8 *)text, mode);
}

static void Snake_ShowTextCenter(u16 y, u8 size, const char *text,
                                 u16 fc, u16 bc, u8 mode)
{
    u16 len = 0;
    const char *p = text;

    while (*p >= ' ' && *p <= '~') {
        len++;
        p++;
    }

    Snake_ShowText((u16)((LCD_W - len * (size / 2)) / 2),
                   y, size, text, fc, bc, mode);
}

static void Snake_DrawHomeFrame(u16 x1, u16 y1, u16 x2, u16 y2, u16 color)
{
    POINT_COLOR = color;
    LCD_DrawRectangle(x1, y1, x2, y2);
    LCD_DrawRectangle((u16)(x1 + 2), (u16)(y1 + 2),
                      (u16)(x2 - 2), (u16)(y2 - 2));
}

static void Snake_DrawHomeGlyph(u16 x, u16 y, u8 glyph, u16 fc, u16 bc)
{
    u8 i, j;
    u16 bits;

    for (i = 0; i < 16; i++) {
        bits = home_author_glyphs[glyph][i];
        for (j = 0; j < 16; j++) {
            
            // �������޸�����������ģ����ţ�ʹ�ò�ͬ������ϵ��
            if (glyph < 2) {
                // ��� 0 �� 1��"����"������ԭ���ߵġ�����ʽ���ϰ취
                GUI_DrawPoint((u16)(x + j), (u16)(y + i),
                              (bits & (u16)(0x8000 >> j)) ? fc : bc);
            } else {
                // ��� 2��3��4��"������"��������ġ�����ʽ���Խ��߷�ת����
                GUI_DrawPoint((u16)(x + i), (u16)(y + j),
                              (bits & (u16)(0x8000 >> j)) ? fc : bc);
            }
            
        }
    }
}

static void Snake_DrawHomeAuthor(u16 y)
{
    u8 i;
    u16 x = 77;

    for (i = 0; i < 5; i++) {
        Snake_DrawHomeGlyph((u16)(x + i * 18), y, i, LGRAY, HOME_NAVY);
    }
}

static void Snake_DrawHomeSnake(void)
{
    u8 i;
    const u16 sx[9] = {38, 54, 70, 86, 102, 118, 134, 150, 166};
    const u16 sy[9] = {104, 104, 104, 92, 92, 92, 104, 104, 104};

    for (i = 0; i < 9; i++) {
        LCD_Fill(sx[i], sy[i], (u16)(sx[i] + 13), (u16)(sy[i] + 13),
                 (i == 8) ? YELLOW : GREEN);
        POINT_COLOR = BLACK;
        LCD_DrawRectangle(sx[i], sy[i], (u16)(sx[i] + 13), (u16)(sy[i] + 13));
    }

    LCD_Fill(176, 108, 180, 112, RED);
    LCD_Fill(170, 98, 172, 100, BLACK);
}

static void Snake_DrawHomeLevels(u8 selected)
{
    u8 i;
    u16 x;
    u16 color;

    LCD_Fill(18, 142, 221, 236, HOME_PANEL);
    Snake_DrawHomeFrame(18, 142, 221, 236, HOME_TEAL);

    Snake_ShowTextCenter(154, 16, "FIVE STAGE ROUTE", WHITE, HOME_PANEL, 1);
    Snake_ShowTextCenter(176, 12, "obstacles  speed  score", LGRAY, HOME_PANEL, 1);

    for (i = 0; i < LEVEL_COUNT; i++) {
        x = (u16)(30 + i * 36);
        if (i == 0) {
            color = GREEN;
        } else if (i == 1) {
            color = CYAN;
        } else if (i == 2) {
            color = HOME_GOLD;
        } else if (i == 3) {
            color = MAGENTA;
        } else {
            color = RED;
        }

        LCD_Fill(x, 200, (u16)(x + 24), 222, color);
        POINT_COLOR = WHITE;
        LCD_DrawRectangle(x, 200, (u16)(x + 24), 222);
        BACK_COLOR = color;
        POINT_COLOR = BLACK;
        LCD_ShowNum((u16)(x + 8), 204, (u32)(i + 1), 1, 16);
    }

    x = (u16)(30 + selected * 36);
    Snake_DrawHomeFrame((u16)(x - 4), 196, (u16)(x + 28), 226, HOME_GOLD);
}

static void Snake_DrawVolumeBar(void)
{
    u8 i;
    u16 x;

    LCD_Fill(42, 154, 197, 210, BLACK);
    for (i = 0; i < VOLUME_MAX; i++) {
        x = (u16)(50 + i * 30);
        LCD_Fill(x, 176, (u16)(x + 20), 202,
                 (i < sound_volume) ? HOME_GOLD : HOME_PANEL);
        POINT_COLOR = WHITE;
        LCD_DrawRectangle(x, 176, (u16)(x + 20), 202);
    }

    POINT_COLOR = WHITE;
    BACK_COLOR = BLACK;
    LCD_ShowString(78, 154, 16, (u8 *)"Volume", 0);
    LCD_ShowNum(150, 154, sound_volume, 1, 16);
}

static void Snake_ShowSettings(void)
{
    u8 last_volume = 0xff;
    u8 raw;

    LCD_Clear(BLACK);
    LCD_Fill(0, 0, LCD_W - 1, 76, HOME_NAVY);
    Snake_ShowTextCenter(22, 16, "SETTINGS", WHITE, HOME_NAVY, 1);
    Snake_ShowTextCenter(48, 12, "Knob changes volume", CYAN, HOME_NAVY, 1);
    Snake_DrawVolumeBar();
    Snake_ShowTextCenter(250, 12, "KEY1: Return", LGRAY, BLACK, 1);

    while (Snake_KeyReadRaw() & KEY_UP_MASK) {
        Delay_ms(20);
    }

    while (1) {
        sound_volume = (u8)((Snake_KnobRead() * (VOLUME_MAX + 1UL)) / 4096UL);
        if (sound_volume > VOLUME_MAX) {
            sound_volume = VOLUME_MAX;
        }

        if (sound_volume != last_volume) {
            Snake_DrawVolumeBar();
            last_volume = sound_volume;
            Snake_AudioUpdateWave();
            if (audio_playing && music_freq != NOTE_REST) {
                Snake_AudioSet(music_freq);
            }
            if (sound_volume != 0) {
                Snake_PlayTone(NOTE_C6, 25);
            }
        }

        raw = Snake_KeyReadRaw();
        if (raw & KEY_UP_MASK) {
            while (Snake_KeyReadRaw() & KEY_UP_MASK) {
                Delay_ms(20);
            }
            LCD_Clear(BLACK);
            Snake_KeyReset();
            Snake_KnobReset();
            return;
        }

        Delay_ms(40);
    }
}

static void Snake_DrawMainMenu(u8 selected_menu)
{
    u16 color0 = (selected_menu == 0) ? HOME_GOLD : HOME_PANEL;
    u16 color1 = (selected_menu == 1) ? HOME_GOLD : HOME_PANEL;
    u16 color2 = (selected_menu == 2) ? HOME_GOLD : HOME_PANEL;

    // ����·�����
    LCD_Fill(0, 125, LCD_W - 1, LCD_H - 1, BLACK);

    // ��ť 1�����˴���
    LCD_Fill(40, 150, 200, 180, color0);
    POINT_COLOR = WHITE;
    LCD_DrawRectangle(40, 150, 200, 180);
    Snake_ShowTextCenter(158, 16, "1. 1P ARCADE", (selected_menu == 0) ? BLACK : WHITE, color0, 1);

    // ��ť 2��˫�˶�ս
    LCD_Fill(40, 195, 200, 225, color1);
    POINT_COLOR = WHITE;
    LCD_DrawRectangle(40, 195, 200, 225);
    Snake_ShowTextCenter(203, 16, "2. 2P VERSUS", (selected_menu == 1) ? BLACK : WHITE, color1, 1);

    // ��ť 3��ϵͳ����
    LCD_Fill(40, 240, 200, 270, color2);
    POINT_COLOR = WHITE;
    LCD_DrawRectangle(40, 240, 200, 270);
    Snake_ShowTextCenter(248, 16, "3. SETTINGS", (selected_menu == 2) ? BLACK : WHITE, color2, 1);

    // �ײ�������ʾ
    Snake_ShowTextCenter(290, 12, "Knob Select, KEY1 Confirm", LGRAY, BLACK, 1);
}
static void Snake_DrawSplashGlyph(u16 x, u16 y, u8 idx, u16 fc, u16 bc)
{
    u8 i, j;
    u16 bits;
    for (i = 0; i < 16; i++) {
        bits = splash_glyphs[idx][i];
        for (j = 0; j < 16; j++) {
            GUI_DrawPoint((u16)(x + i), (u16)(y + j),
                          (bits & (u16)(0x8000 >> j)) ? fc : bc);
        }
    }
}

static void Snake_ShowSplash(void)
{
    u8 i;

    LCD_Clear(BLACK);

    POINT_COLOR = YELLOW;
    BACK_COLOR = BLACK;
    LCD_ShowString(62, 50, 24, (u8 *)"SnakePilot", 0);

    POINT_COLOR = CYAN;
    LCD_ShowString(64, 90, 16, (u8 *)"STM32 SNAKE GAME", 0);

    for (i = 0; i < 8; i++) {
        Snake_DrawSplashGlyph((u16)(56 + i * 16), 140, i, WHITE, BLACK);
    }

    POINT_COLOR = LGRAY;
    LCD_ShowString(80, 190, 12, (u8 *)"Project Team", 0);

    POINT_COLOR = LGRAY;
    LCD_ShowString(70, 280, 12, (u8 *)"Press KEY1 to Enter", 0);

    while (Snake_KeyReadRaw() & KEY_UP_MASK) {
        Delay_ms(20);
    }
    while (!(Snake_KeyReadRaw() & KEY_UP_MASK)) {
        Delay_ms(20);
    }
    Delay_ms(200);
    Snake_KeyReset();
}


static void Snake_ShowHome(void)
{
    u8 i, j; 
    u16 adc_value;
    u8 raw_key;

    // UI ״̬����0 = ��ҳ���˵���1 = ѡ�ؽ���
    u8 ui_state = 0; 
    
    u8 menu_selected = 0;
    u8 last_menu_selected = 0xff;
    u8 level_selected = Snake_KnobLevel();
    u8 last_level_selected = 0xff;

    LCD_Clear(BLACK);
    LCD_Fill(0, 0, LCD_W - 1, 78, HOME_NAVY);
    LCD_Fill(0, 78, LCD_W - 1, 124, HOME_BLUE);
    LCD_Fill(0, 124, LCD_W - 1, LCD_H - 1, BLACK);

    POINT_COLOR = GRAYBLUE;
    for (i = 0; i < 6; i++) {
        LCD_DrawLine((u16)(i * 46), 76, (u16)(i * 46 + 24), 122);
    }

    Snake_ShowTextCenter(20, 16, "SnakePilot", WHITE, HOME_NAVY, 1);
    Snake_ShowTextCenter(42, 12, "STM32 SMART SNAKE", CYAN, HOME_NAVY, 1);
    Snake_DrawHomeAuthor(61);
    Snake_DrawHomeSnake();

    Snake_MusicSelect(music_home, MUSIC_COUNT(music_home));

    while (Snake_KeyReadRaw() & KEY_UP_MASK) {
        Snake_MusicTick(20);
    }

    while (1) {
        for (i = 0; i < 25; i++) {
            adc_value = Snake_KnobRead();
            raw_key = Snake_KeyReadRaw();

            if (ui_state == 0) {
                // ================= ״̬ 0�����˵� =================
                // ����ť�� 0-4095 ӳ�䵽 3 ���˵��� (4096/3 = 1365)
                menu_selected = (u8)(adc_value / 1365);
                if (menu_selected > 2) menu_selected = 2;

                if (menu_selected != last_menu_selected) {
                    Snake_DrawMainMenu(menu_selected);
                    last_menu_selected = menu_selected;
                }

                if (raw_key & KEY_UP_MASK) {
                    Snake_Beep(60);
                    while (Snake_KeyReadRaw() & KEY_UP_MASK) Snake_MusicTick(20);

                    if (menu_selected == 0) {
                        // ѡ�� 1P����ת��ѡ��״̬
                        ui_state = 1;
                        LCD_Fill(0, 125, LCD_W - 1, LCD_H - 1, BLACK); // ����·�����
                        last_level_selected = 0xff; // ǿ���ػ�ѡ��UI
                    } 
                    else if (menu_selected == 1) {
                        // ѡ�� 2P��ֱ�ӿ�ʼ˫�˶�ս
                        game_mode = 2;
                        match_timer_s = 120;
                        start_level = 0;
                        Delay_ms(120);
                        LCD_Clear(BLACK);
                        Snake_AudioStop();
                        Snake_KeyReset();
                        return;
                    } 
                    else if (menu_selected == 2) {
                        // ѡ�����ã�������������
                        Snake_AudioStop();
                        Snake_ShowSettings();
                        
                        // �����÷��غ����»���������������ϰ벿��
                        LCD_Clear(BLACK);
                        LCD_Fill(0, 0, LCD_W - 1, 78, HOME_NAVY);
                        LCD_Fill(0, 78, LCD_W - 1, 124, HOME_BLUE);
                        POINT_COLOR = GRAYBLUE;
                        for (j = 0; j < 6; j++) {
                            LCD_DrawLine((u16)(j * 46), 76, (u16)(j * 46 + 24), 122);
                        }
                        Snake_ShowTextCenter(20, 16, "SnakePilot", WHITE, HOME_NAVY, 1);
                        Snake_ShowTextCenter(42, 12, "STM32 SMART SNAKE", CYAN, HOME_NAVY, 1);
                        Snake_DrawHomeAuthor(61);
                        Snake_DrawHomeSnake();
                        
                        last_menu_selected = 0xff; // ǿ���ػ�˵�
                        Snake_MusicSelect(music_home, MUSIC_COUNT(music_home));
                    }
                }
            } 
            else if (ui_state == 1) {
                // ================= ״̬ 1��ѡ�ؽ��� =================
                level_selected = (u8)(adc_value / KNOB_LEVEL_STEP);
                if (level_selected >= LEVEL_COUNT) level_selected = LEVEL_COUNT - 1;

                if (level_selected != last_level_selected) {
                    LCD_Fill(0, 125, LCD_W - 1, 280, BLACK); // ���ѡ������
                    Snake_DrawHomeLevels(level_selected);
                    Snake_ShowTextCenter(250, 12, "KEY1: Start", GREEN, BLACK, 1);
                    Snake_ShowTextCenter(270, 12, "KEY4: Back to Menu", LGRAY, BLACK, 1);
                    last_level_selected = level_selected;
                }

                if (raw_key & KEY_UP_MASK) { // KEY1 ��ʼ��Ϸ
                    Snake_Beep(60);
                    while (Snake_KeyReadRaw() & KEY_UP_MASK) Snake_MusicTick(20);
                    game_mode = 1;
                    start_level = level_selected;
                    Delay_ms(120);
                    LCD_Clear(BLACK);
                    Snake_AudioStop();
                    Snake_KeyReset();
                    return;
                } 
                else if (raw_key & KEY_RIGHT_MASK) { // KEY4 �������˵�
                    Snake_Beep(60);
                    while (Snake_KeyReadRaw() & KEY_RIGHT_MASK) Snake_MusicTick(20);
                    ui_state = 0; // �л�״̬ 0
                    last_menu_selected = 0xff; // ǿ���ػ�˵�
                }
            }
            Snake_MusicTick(20);
        }
    }
}

// �滻ԭ���� Snake_ShowDirection
static void Snake_ShowDirection(void)
{
    LED1(1);
    LED2(1);
    LED3(1);
    LED4(1);

    // ������1���ˣ���ȫ�𣻷�����ʾ���1�ķ���
    if (players[0].is_dead) return;

    if (players[0].dir == DIR_UP) {
        LED1(0);
    } else if (players[0].dir == DIR_DOWN) {
        LED2(0);
    } else if (players[0].dir == DIR_LEFT) {
        LED3(0);
    } else {
        LED4(0);
    }
}

static char Snake_MapCell(u8 x, u8 y)
{
    return level_map[level_index][y][x];
}

// �滻ԭ���� Snake_OnSnake
static u8 Snake_OnAnySnake(u8 x, u8 y)
{
    int p;
    u16 i;
    for (p = 0; p < game_mode; p++) {
        if (players[p].is_dead) continue; // ���ߵ�ʬ���Ͽ���ˢʳ��
        
        // ���������ߵ����нڵ�
        for (i = 0; i < players[p].len; i++) {
            if (players[p].x[i] == x && players[p].y[i] == y) {
                return 1; // ���걻ռ����
            }
        }
    }
    return 0;
}

// �滻ԭ���� Snake_CellCanHoldFood
static u8 Snake_CellCanHoldFood(u8 x, u8 y)
{
    if (Snake_MapCell(x, y) != '.') {
        return 0; // ���ǿյأ����ܷ�ʳ��
    }

    // ������д�ĺ�����ֻҪ�����κλ������ϾͿ��Է�
    return (u8)(!Snake_OnAnySnake(x, y));
}

static void Snake_DrawCell(u8 x, u8 y, u16 color)
{
    u16 px = BOARD_X + (u16)x * CELL_SIZE;
    u16 py = BOARD_Y + (u16)y * CELL_SIZE;

    LCD_Fill(px + 1, py + 1, px + CELL_SIZE - 2, py + CELL_SIZE - 2, color);
}

static void Snake_DrawMapCell(u8 x, u8 y)
{
    char c = Snake_MapCell(x, y);

    if (c == '#') {
        Snake_DrawCell(x, y, GRAY);
    } else if (c == 'A') {
        Snake_DrawCell(x, y, CYAN);
    } else if (c == 'B') {
        Snake_DrawCell(x, y, MAGENTA);
    } else {
        Snake_DrawCell(x, y, BLACK);
    }
}

static void Snake_DrawFood(void)
{
    if (food_type == FOOD_POISON) {
        Snake_DrawCell(food_x, food_y, MAGENTA);
    } else if (food_type == FOOD_BONUS) {
        Snake_DrawCell(food_x, food_y, CYAN);
    } else {
        Snake_DrawCell(food_x, food_y, RED);
    }
}

static void Snake_SetStatus(const char *msg)
{
    status_msg = msg;
}

static void Snake_DrawHeader(void)
{
    LCD_Fill(0, 0, LCD_W - 1, BOARD_Y - 8, DARKBLUE);
    POINT_COLOR = WHITE;
    BACK_COLOR = DARKBLUE;

    LCD_ShowString(6, 4, 16, (u8 *)"SnakeLab", 0);
    LCD_ShowString(88, 4, 16, (u8 *)"L", 0);
    LCD_ShowNum(102, 4, (u32)(level_index + 1), 1, 16);
    LCD_ShowString(122, 4, 16, (u8 *)level_name[level_index], 0);

    // �����ķ������������л� UI ����
    if (game_mode == 1) {
        // --- ����ģʽ����ʾ��������߷֡�����������ʱ ---
        LCD_ShowString(6, 24, 16, (u8 *)"S:", 0);
        // ע��������õ��� players[0].score
        LCD_ShowNum(28, 24, players[0].score, 3, 16); 
        LCD_ShowString(70, 24, 16, (u8 *)"B:", 0);
        LCD_ShowNum(92, 24, high_score, 3, 16);
        LCD_ShowString(134, 24, 16, (u8 *)"HP:", 0);
        LCD_ShowNum(166, 24, lives, 1, 16);
        LCD_ShowString(190, 24, 16, (u8 *)"T:", 0);
        if (level_time_limit[level_index] == 0) {
            LCD_ShowString(212, 24, 16, (u8 *)"--", 0);
        } else {
            LCD_ShowNum(212, 24, time_left, 2, 16);
        }
    } else {
        // --- ˫��ģʽ����ʾ P1 ������P2 ������ȫ�ֶ�ս����ʱ ---
        POINT_COLOR = GREEN;
        LCD_ShowString(6, 24, 16, (u8 *)"P1:", 0);
        LCD_ShowNum(30, 24, players[0].score, 3, 16);
        
        POINT_COLOR = CYAN; // P2 ����ɫ
        LCD_ShowString(80, 24, 16, (u8 *)"P2:", 0);
        LCD_ShowNum(104, 24, players[1].score, 3, 16);
        
        POINT_COLOR = WHITE;
        LCD_ShowString(154, 24, 16, (u8 *)"Time:", 0);
        LCD_ShowNum(194, 24, match_timer_s, 3, 16);
    }

    POINT_COLOR = WHITE;
    LCD_ShowString(6, 48, 16, (u8 *)status_msg, 0);
}

static void Snake_Render(void)
{
    u8 x;
    u8 y;
    int p;
    u16 i;
    u16 body_color;

    // 1. ������״̬��
    Snake_DrawHeader();
    
    // 2. �����Ϸ�����򱳾�ɫ
    LCD_Fill(BOARD_X, BOARD_Y, BOARD_X + GRID_COLS * CELL_SIZE - 1,
             BOARD_Y + GRID_ROWS * CELL_SIZE - 1, BLACK);

    // 3. ����ͼ�ϵ��ϰ���ʹ�����
    for (y = 0; y < GRID_ROWS; y++) {
        for (x = 0; x < GRID_COLS; x++) {
            Snake_DrawMapCell(x, y);
        }
    }

    // 4. ����Ϸ����Ļ�ɫ��߿�
    POINT_COLOR = GRAY;
    LCD_DrawRectangle(BOARD_X - 1, BOARD_Y - 1,
                      BOARD_X + GRID_COLS * CELL_SIZE,
                      BOARD_Y + GRID_ROWS * CELL_SIZE);

    // 5. ��ʳ��
    Snake_DrawFood();

    // ==========================================
    // 6. ��������д���������������д��������
    // ==========================================
    for (p = 0; p < game_mode; p++) {
        // ���������ҵ����Ѿ����ˣ��Ͳ��������������
        if (players[p].is_dead) {
            continue; 
        }

        // P1 ����ɫ���壬P2 ����ɫ����
        body_color = (p == 0) ? GREEN : BLUE; 

        // �����ⳤ���ߵ����нڵ�
        for (i = 0; i < players[p].len; i++) {
            if (i == 0) {
                // ����ͷ��������ͷ���û�ɫ����ʾ����
                Snake_DrawCell(players[p].x[i], players[p].y[i], YELLOW);
            } else {
                // ��������ʹ����Ҷ�Ӧ��ר����ɫ
                Snake_DrawCell(players[p].x[i], players[p].y[i], body_color);
            }
        }
    }
}

static void Snake_ShowCenter(const char *line1, const char *line2)
{
    LCD_Fill(20, 132, LCD_W - 21, 198, BLACK);
    POINT_COLOR = YELLOW;
    BACK_COLOR = BLACK;
    LCD_ShowString(48, 144, 24, (u8 *)line1, 0);
    POINT_COLOR = WHITE;
    LCD_ShowString(42, 176, 16, (u8 *)line2, 0);
}

static void Snake_WaitKey1(void)
{
    Snake_AudioStop();

    while (Snake_KeyReadRaw() & KEY_UP_MASK) {
        Delay_ms(20);
    }

    while (!(Snake_KeyReadRaw() & KEY_UP_MASK)) {
        Delay_ms(20);
    }

    Delay_ms(250);
    Snake_KeyReset();
}

static void Snake_PlaceFood(void)
{
    u16 tries;
    u8 x;
    u8 y;

    for (tries = 0; tries < 700; tries++) {
        x = (u8)Snake_Rand(GRID_COLS);
        y = (u8)Snake_Rand(GRID_ROWS);
        if (Snake_CellCanHoldFood(x, y)) {
            food_x = x;
            food_y = y;
            break;
        }
    }

    if (tries >= 700) {
        for (y = 0; y < GRID_ROWS; y++) {
            for (x = 0; x < GRID_COLS; x++) {
                if (Snake_CellCanHoldFood(x, y)) {
                    food_x = x;
                    food_y = y;
                    y = GRID_ROWS;
                    break;
                }
            }
        }
    }

    if (level_index == 3) {
        u8 r = (u8)Snake_Rand(10);
        if (r < 2) {
            food_type = FOOD_POISON;
        } else if (r == 9) {
            food_type = FOOD_BONUS;
        } else {
            food_type = FOOD_NORMAL;
        }
    } else {
        food_type = FOOD_NORMAL;
    }
}

static void Snake_ResetSnake(void)
{
    int p;
    int i; // ���޸������� i ��ȡ�����Ϸ�����
    paused = 0;
    time_acc_ms = 0;

    for (p = 0; p < game_mode; p++) {
        players[p].len = 4;
        players[p].dir = DIR_RIGHT;
        players[p].next_dir = DIR_RIGHT;
        players[p].is_dead = 0;
        players[p].respawn_timer = 0;

        players[p].x[0] = 7;
        players[p].y[0] = (p == 0) ? 10 : 5; 

        // ���޸�����ȥ���� int��ֱ��ʹ��ǰ�涨��� i
        for (i = 1; i < 4; i++) {
            players[p].x[i] = players[p].x[0] - i;
            players[p].y[i] = players[p].y[0];
        }
    }

    Snake_KeyReset();
    Snake_KnobReset();
    Snake_ShowDirection();
}

static void Snake_StartLevel(u8 lv)
{
    level_index = lv;
    level_score = 0;
    time_left = level_time_limit[level_index];
    Snake_SetStatus("K1+K2 Pause");
    Snake_MusicSetLevel(level_index);
    Snake_ResetSnake();
    rng_state ^= 0x5a5a0000u + score + GPIO_ReadInputData(GPIOA);
    Snake_PlaceFood();
    Snake_Render();
}

static void Snake_StartGame(void)
{
    score = 0;
    lives = 3;
    Snake_StartLevel(start_level);
}

static SnakeDir Snake_KeyToDir(u8 key_bit)
{
    if (key_bit == KEY_UP_MASK) return DIR_UP;
    if (key_bit == KEY_DOWN_MASK) return DIR_DOWN;
    if (key_bit == KEY_LEFT_MASK) return DIR_LEFT;
    return DIR_RIGHT;
}

static SnakeDir Snake_RelativeTurn(SnakeDir base, u8 knob_event)
{
    if (knob_event == KNOB_LEFT_EVENT) {
        if (base == DIR_UP) return DIR_LEFT;
        if (base == DIR_DOWN) return DIR_RIGHT;
        if (base == DIR_LEFT) return DIR_DOWN;
        return DIR_UP;
    }

    if (base == DIR_UP) return DIR_RIGHT;
    if (base == DIR_DOWN) return DIR_LEFT;
    if (base == DIR_LEFT) return DIR_UP;
    return DIR_DOWN;
}

static u8 Snake_PopDirectionKey(void)
{
    u8 key = 0;

    if (key_press_latch & KEY_UP_MASK) {
        key |= KEY_UP_MASK;
        key_press_latch &= (u8)(~KEY_UP_MASK);
    }
    if (key_press_latch & KEY_DOWN_MASK) {
        key |= KEY_DOWN_MASK;
        key_press_latch &= (u8)(~KEY_DOWN_MASK);
    }

    return key;
}

static void Snake_HandleInput(void)
{
    u8 key;
    u8 knob_event;

    Snake_KeyScan();
    Snake_KnobScan();
    knob_event = Snake_KnobPopEvent();

    // KEY3: toggle pause (edge-triggered, single press)
    if (key_press_latch & KEY_LEFT_MASK) {
        key_press_latch &= (u8)(~KEY_LEFT_MASK);
        if (!pause_lock) {
            paused = (u8)!paused;
            pause_lock = 1;
            key_press_latch &= (u8)(~(KEY_UP_MASK | KEY_DOWN_MASK));
            if (paused) Snake_AudioStop();
            else if (music_left_ms != 0) Snake_AudioSet(music_freq);
            Snake_SetStatus(paused ? "PAUSED" : "RUNNING");
            Snake_DrawHeader();
            Snake_Beep(35);
        }
    }

    // KEY4: exit to home when paused
    if (paused && (key_press_latch & KEY_RIGHT_MASK)) {
        key_press_latch &= (u8)(~KEY_RIGHT_MASK);
        exit_to_home = 1;
        return;
    }

    // KEY1+KEY2 held together: pause (original behaviour)
    if ((key_stable & KEY_PAUSE_MASK) == KEY_PAUSE_MASK) {
        if (!pause_lock) {
            paused = (u8)!paused;
            pause_lock = 1;
            key_press_latch = 0;
            if (paused) Snake_AudioStop();
            else if (music_left_ms != 0) Snake_AudioSet(music_freq);
            Snake_SetStatus(paused ? "PAUSED" : "RUNNING");
            Snake_DrawHeader();
            Snake_Beep(35);
        }
        return;
    }
    pause_lock = 0;

    if (paused) return;

    key = Snake_PopDirectionKey();

    // KEY1: relative left turn, KEY2: relative right turn
    if (key != 0 && !players[0].is_dead) {
        if (key & KEY_UP_MASK) {
            players[0].next_dir = Snake_RelativeTurn(players[0].next_dir, KNOB_LEFT_EVENT);
        }
        if (key & KEY_DOWN_MASK) {
            players[0].next_dir = Snake_RelativeTurn(players[0].next_dir, KNOB_RIGHT_EVENT);
        }
    }

    // P2 knob relative control (2P mode only)
    if (game_mode == 2 && knob_event != 0 && !players[1].is_dead) {
        players[1].next_dir = Snake_RelativeTurn(players[1].next_dir, knob_event);
    }
}

// ==================== 1. ���������� ====================
static u8 Snake_FindOtherPortal(char portal, u8 *x, u8 *y)
{
    u8 ix;
    u8 iy;
    char other = (portal == 'A') ? 'B' : 'A';

    for (iy = 0; iy < GRID_ROWS; iy++) {
        for (ix = 0; ix < GRID_COLS; ix++) {
            if (Snake_MapCell(ix, iy) == other) {
                *x = ix;
                *y = iy;
                return 1;
            }
        }
    }
    return 0;
}

static void Snake_UpdateBest(void)
{
    if (score > high_score) {
        high_score = score;
    }
}

static u8 Snake_HitPlayer(u8 x, u8 y, u8 p_idx, u16 limit) 
{
    u16 i;
    for (i = 0; i < limit; i++) {
        if (players[p_idx].x[i] == x && players[p_idx].y[i] == y) {
            return 1;
        }
    }
    return 0;
}

// ���޸�ʧ�ٵĺ����������ݹؿ���̬�����ߵ��ƶ���ʱ(�ٶ�)
static u16 Snake_StepDelay(void)
{
    u16 delay = 220 - (level_index * 30); // �ؿ�Խ�ߣ���ʱԽС(Խ��)
    if (delay < 60) {
        delay = 60; // ��������ٶ�
    }
    return delay;
}

// ==================== 2. �����ƶ����� ====================
static u8 Snake_Step(void)
{
    int p, i, other; 
    int nx[2] = {-1, -1};
    int ny[2] = {-1, -1};
    u8 dead_this_turn[2] = {0, 0};
    u8 eat[2] = {0, 0};
    char cell;
    u8 tx, ty;
    u16 check_len_self, check_len_other;
    u8 level_done = 0; 

    // --- ��һ�׶Σ�Ԥ��λ�� ---
    for (p = 0; p < game_mode; p++) {
        if (players[p].is_dead) {
            if (players[p].respawn_timer > 0) {
                players[p].respawn_timer -= 200; 
            }
            if (players[p].respawn_timer <= 0) {
                players[p].is_dead = 0;
                players[p].len = 4;
                players[p].dir = DIR_RIGHT;
                players[p].next_dir = DIR_RIGHT;
                players[p].x[0] = 7; 
                players[p].y[0] = (p == 0) ? 10 : 5;
                for (i = 1; i < 4; i++) {
                    players[p].x[i] = players[p].x[0] - i;
                    players[p].y[i] = players[p].y[0];
                }
            } else {
                continue; // ���޸�����Bug�������ڶ�������ߣ�ֱ���������غ�
            }
        }

        // ������ɾ���Ĵ�������ˡ���������ͷ����һ������
        players[p].dir = players[p].next_dir;
        nx[p] = players[p].x[0];
        ny[p] = players[p].y[0];

        if (players[p].dir == DIR_UP) ny[p]--;
        else if (players[p].dir == DIR_DOWN) ny[p]++;
        else if (players[p].dir == DIR_LEFT) nx[p]--;
        else nx[p]++;

        // Ԥ�⣺�Ƿ�ײǽ
        if (nx[p] < 0 || nx[p] >= GRID_COLS || ny[p] < 0 || ny[p] >= GRID_ROWS) {
            dead_this_turn[p] = 1;
            continue;
        }

        cell = Snake_MapCell((u8)nx[p], (u8)ny[p]);
        if (cell == '#') {
            dead_this_turn[p] = 1;
            continue;
        }

        // Ԥ�⣺�Ƿ���˴�����
        if (cell == 'A' || cell == 'B') {
            tx = (u8)nx[p];
            ty = (u8)ny[p];
            if (Snake_FindOtherPortal(cell, &tx, &ty)) {
                nx[p] = tx;
                ny[p] = ty;
                Snake_SetStatus("PORTAL");
                Snake_PlayTone(NOTE_D6, 60);
            }
        }
    }

    // --- �ڶ��׶Σ�˫����ײ�ж� ---
    if (game_mode == 2 && !players[0].is_dead && !players[1].is_dead 
        && !dead_this_turn[0] && !dead_this_turn[1]) {
        if (nx[0] == nx[1] && ny[0] == ny[1]) {
            dead_this_turn[0] = 1;
            dead_this_turn[1] = 1;
            Snake_SetStatus("HEAD TO HEAD!");
        }
    }

    for (p = 0; p < game_mode; p++) {
        if (players[p].is_dead || dead_this_turn[p]) continue;

        eat[p] = (nx[p] == food_x && ny[p] == food_y);
        check_len_self = eat[p] ? players[p].len : (players[p].len - 1);

        if (Snake_HitPlayer((u8)nx[p], (u8)ny[p], p, check_len_self)) {
            dead_this_turn[p] = 1;
            continue;
        }

        if (game_mode == 2) {
            other = 1 - p;
            if (!players[other].is_dead && !dead_this_turn[other]) {
                check_len_other = eat[other] ? players[other].len : (players[other].len - 1);
                if (Snake_HitPlayer((u8)nx[p], (u8)ny[p], other, check_len_other)) {
                    dead_this_turn[p] = 1;
                    Snake_SetStatus(p == 0 ? "P2 KILLS P1!" : "P1 KILLS P2!");
                }
            }
        }
    }

    // --- �����׶Σ��ƶ������ ---
    for (p = 0; p < game_mode; p++) {
        if (players[p].is_dead) continue;

        if (dead_this_turn[p]) {
            if (game_mode == 1) return STEP_DEAD; 
            else {
                players[p].is_dead = 1;
                players[p].respawn_timer = 5000; 
                Snake_PlayTone(NOTE_C4, 150);
            }
            continue;
        }

        if (eat[p] && food_type != FOOD_POISON && players[p].len < MAX_SNAKE_LEN) {
            players[p].len++;
        }

        for (i = players[p].len - 1; i > 0; i--) {
            players[p].x[i] = players[p].x[i - 1];
            players[p].y[i] = players[p].y[i - 1];
        }
        players[p].x[0] = (u8)nx[p];
        players[p].y[0] = (u8)ny[p];

        // �ҵ���δ��� (����� 1017 ������)
        if (eat[p]) {
            if (food_type == FOOD_POISON) {
                if (players[p].score > 0) players[p].score--;
                Snake_SetStatus("POISON");
                Snake_PlayTone(NOTE_D4, 120);
            } else if (food_type == FOOD_BONUS) {
                players[p].score += 2;
                level_score += 2; 
                Snake_SetStatus("BONUS");
                Snake_BeepLevel();
            } else {
                players[p].score++;
                level_score++; 
                Snake_SetStatus("FOOD");
                Snake_PlayTone(NOTE_C6, 30);
            }
            
            if (players[p].score > high_score) high_score = players[p].score;
            
            // �������޸�����ֻ�����ڵ���ģʽ�´���ͨ�أ�
            if (game_mode == 1 && level_score >= level_target[level_index]) {
                level_done = 1; 
            }

            Snake_PlaceFood(); 
        }
    }

    Snake_Render();
    if (level_done) return STEP_LEVEL_DONE;
    return STEP_ALIVE;
}

// ==================== 3. ��Ϸ���̿��� ====================
static u8 Snake_TimerTick(u16 ms)
{
    time_acc_ms = (u16)(time_acc_ms + ms);
    while (time_acc_ms >= 1000) {
        time_acc_ms = (u16)(time_acc_ms - 1000);
        
        // ����ģʽ����ʱ
        if (game_mode == 2) {
            if (match_timer_s > 0) {
                match_timer_s--;
                Snake_DrawHeader(); // ˢ����Ļ�ϵ�����
            }
            if (match_timer_s == 0) return 2; // ���� 2 ����˫�˶�սʱ�䵽
        } else {
            if (level_time_limit[level_index] > 0) {
                if (time_left > 0) {
                    time_left--;
                    Snake_DrawHeader();
                }
                if (time_left == 0) return 0; // ���� 0 �������˴��س�ʱ
            }
        }
    }
    return 1; // ���� 1 ������������
}

static u8 Snake_WaitStep(u16 ms)
{
    u16 elapsed = 0;
    u8 tick_res;
    while (elapsed < ms) {
        Snake_HandleInput();
        if (exit_to_home) return 3;
        if (paused) {
            Delay_ms(20);
            continue;
        }
        Snake_MusicTick(MUSIC_TICK_MS);
        elapsed = (u16)(elapsed + MUSIC_TICK_MS);
        
        tick_res = Snake_TimerTick(MUSIC_TICK_MS);
        if (tick_res != 1) {
            return tick_res; // �ѳ�ʱ���һ·���ϴ�
        }
    }
    return 1;
}

static u8 Snake_LoseLife(const char *reason)
{
    if (lives > 0) lives--;
    Snake_UpdateBest();
    Snake_SetStatus(reason);
    Snake_Render();
    Snake_PlayTone(NOTE_C4, 150);
    Snake_PlayTone(NOTE_G3, 180);

    if (lives == 0) return 0;

    Snake_ShowCenter("LIFE LOST", "Resume same level");
    Delay_ms(800);
    time_left = level_time_limit[level_index];
    Snake_ResetSnake();
    Snake_PlaceFood();
    Snake_SetStatus("TRY AGAIN");
    Snake_Render();
    return 1;
}

static void Snake_GameOver(void)
{
    Snake_UpdateBest();
    Snake_ShowCenter("GAME OVER", "Press KEY1");
    Snake_PlayTone(NOTE_C4, 160);
    Snake_PlayTone(NOTE_G3, 230);
    Snake_WaitKey1();
}

static void Snake_NextLevel(void)
{
    if (level_index + 1 >= LEVEL_COUNT) {
        Snake_UpdateBest();
        Snake_ShowCenter("YOU WIN", "Press KEY1");
        Snake_BeepLevel();
        Snake_WaitKey1();
        Snake_StartGame();
    } else {
        Snake_ShowCenter("LEVEL CLEAR", "Next level");
        Snake_BeepLevel();
        Delay_ms(900);
        Snake_StartLevel((u8)(level_index + 1));
    }
}

// ������˫��ģʽ����ʱ��������
static void Snake_MatchOver(void)
{
    Snake_AudioStop();
    Snake_PlayTone(NOTE_C5, 200);
    Snake_PlayTone(NOTE_E5, 200);
    Snake_PlayTone(NOTE_G5, 400);
    
    LCD_Fill(20, 132, LCD_W - 21, 198, BLACK);
    POINT_COLOR = YELLOW;
    BACK_COLOR = BLACK;
    LCD_ShowString(70, 144, 24, (u8 *)"TIME UP!", 0);
    
    // �̼��ķ����Ա�
    POINT_COLOR = WHITE;
    if (players[0].score > players[1].score) {
        POINT_COLOR = GREEN;
        LCD_ShowString(60, 176, 16, (u8 *)"P1 WINS!!", 0);
    } else if (players[1].score > players[0].score) {
        POINT_COLOR = CYAN;
        LCD_ShowString(60, 176, 16, (u8 *)"P2 WINS!!", 0);
    } else {
        LCD_ShowString(76, 176, 16, (u8 *)"DRAW!", 0);
    }
    
    Snake_WaitKey1();
}

// ==================== 4. ��������� ====================
// ==================== 4. ��������� ====================
int main(void)
{
    u8 step_result;
    u8 wait_result; // �������ڽ�Ӧ����ʱ����ı���

    SystemInit();
    GPIO_Configuration();
    Snake_ADCConfiguration();
    Snake_AudioInit();
    LCD_Init();
    LCD_Clear(BLACK);
    BEEP(0);

    Snake_ShowSplash();
    Snake_ShowHome();
    Snake_StartGame();

    while (1) {
        wait_result = Snake_WaitStep(Snake_StepDelay());
        
        // ��������ʱ���������
        if (wait_result == 0) { 
            // ����ģʽ��ʱ����һ����
            if (!Snake_LoseLife("TIME OUT")) {
                Snake_GameOver();
                Snake_StartGame();
            }
            continue;
        } else if (wait_result == 3) {
            exit_to_home = 0;
            Snake_AudioStop();
            Snake_ShowHome();
            Snake_StartGame();
            continue;
        } else if (wait_result == 2) {
            // ˫��ģʽʱ�䵽������ʤ�������
            Snake_MatchOver();
            Snake_ShowHome(); // ��������߻�������
            Snake_StartGame();
            continue;
        }

        step_result = Snake_Step();
        if (step_result == STEP_DEAD) {
            if (!Snake_LoseLife("CRASH")) {
                Snake_GameOver();
                Snake_StartGame();
            }
        } else if (step_result == STEP_LEVEL_DONE) {
            Snake_NextLevel();
        }
    }
}
