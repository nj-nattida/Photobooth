/**
  ******************************************************************************
  * @file           : buzzer.c
  * @brief          : บัซเซอร์ / เพลง / เสียงชัตเตอร์ (ย้ายออกจาก main.c)
  ******************************************************************************
  */

#include "buzzer.h"
#include "app_config.h"
#include "tim.h"

/* ================== ค่า handle ของบัซเซอร์ ================== */
#define BUZ_TIM   htim2
#define BUZ_CH    TIM_CHANNEL_1

/* ================== เพลง ================== */
static const uint16_t melody[] = {
    REST,

    NOTE_E4, NOTE_DS4, NOTE_B3, NOTE_E4, NOTE_DS4, NOTE_B3,
    NOTE_E4, NOTE_DS4, NOTE_B3, NOTE_E4, NOTE_FS4, NOTE_GS4,
    NOTE_B4, NOTE_CS5, NOTE_E5, NOTE_A5, NOTE_GS5, NOTE_FS5,
    NOTE_D5, NOTE_D5, NOTE_E5, NOTE_FS5, NOTE_E5,
    NOTE_B4, NOTE_GS4, NOTE_A5, NOTE_B4,
    NOTE_DS5, NOTE_E5,
    NOTE_B4, NOTE_CS5, NOTE_E5, NOTE_A5, NOTE_GS5,
    NOTE_DS5,
    NOTE_B5, NOTE_A5, NOTE_GS5,

    NOTE_E5, NOTE_E5, NOTE_E5, NOTE_FS5, NOTE_FS5, NOTE_FS5,
    NOTE_GS5, NOTE_GS5, NOTE_GS5, NOTE_DS5, NOTE_DS5, NOTE_DS5,

    NOTE_CS5, NOTE_E4, NOTE_CS5, NOTE_B4,
    NOTE_CS5, NOTE_B4, NOTE_GS4, NOTE_A4,
    NOTE_B4, NOTE_A4, NOTE_GS4, NOTE_E4,
    NOTE_E4
};
static const uint8_t durations[] = {
    4,

    4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4,
    2, 4, 4, 4, 4,
    2, 4, 4, 4,
    2, 2,
    4, 4, 4, 4, 4,
    2,
    4, 4, 4,

    4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4,

    2, 4, 2, 4,
    2, 2, 4, 4,
    2, 2, 4, 4,
    1,
};

#define SONG_LEN_A  (sizeof(melody) / sizeof(melody[0]))
#define SONG_LEN_B  (sizeof(durations) / sizeof(durations[0]))
#define SONG_LEN    (SONG_LEN_A < SONG_LEN_B ? SONG_LEN_A : SONG_LEN_B)

static uint8_t  melody_on = 0;
static uint32_t note_t0   = 0;
static uint16_t note_idx  = 0;

static uint32_t shutter_off_at = 0;   /* 0 = ไม่มีเสียงชัตเตอร์ค้างอยู่ */

/* ================== Buzzer ================== */
void Buzzer_Silence(void)
{
    __HAL_TIM_SET_AUTORELOAD(&BUZ_TIM, 999);
    __HAL_TIM_SET_COMPARE(&BUZ_TIM, BUZ_CH, 1000);
    __HAL_TIM_SET_COUNTER(&BUZ_TIM, 0);
}

void Buzzer_Tone(uint16_t freq)
{
    if (freq == 0) {
        Buzzer_Silence();
        return;
    }
    uint32_t arr = BUZ_CLK / freq - 1;
    __HAL_TIM_SET_AUTORELOAD(&BUZ_TIM, arr);
    __HAL_TIM_SET_COMPARE(&BUZ_TIM, BUZ_CH, (arr + 1) / 2);
    __HAL_TIM_SET_COUNTER(&BUZ_TIM, 0);
}

/* ================== Melody ================== */
void Melody_Start(void)
{
    melody_on = 1;
    note_idx  = 0;
    note_t0   = HAL_GetTick();
    Buzzer_Tone(melody[0]);
}

void Melody_Stop(void)
{
    melody_on = 0;
    Buzzer_Tone(0);
}

void Melody_Update(void)
{
    if (!melody_on) return;

    uint32_t el    = HAL_GetTick() - note_t0;
    uint32_t dur   = 1000 / durations[note_idx];
    uint32_t total = dur + dur * 3 / 10;      /* โน้ต บวกเว้น 30 เปอร์เซ็นต์ เหมือนสเก็ตช์ */

    if (el >= total) {
        note_idx++;
        if (note_idx >= SONG_LEN) {
            Melody_Start();                    /* วนซ้ำ ใช้ Melody_Stop แทนถ้าให้เล่นรอบเดียว */
            return;
        }
        note_t0 = HAL_GetTick();
        Buzzer_Tone(melody[note_idx]);
    } else if (el >= dur) {
        Buzzer_Tone(0);
    }
}

uint8_t Melody_IsPlaying(void)
{
    return melody_on;
}

/* ================== Shutter beep (non-blocking) ================== */
/* เรียกตอนถ่ายรูปสำเร็จ: ลั่นเสียงสั้น ๆ แบบไม่บล็อก
   ข้ามไปถ้ามีเพลงกำลังเล่น (ตอน print) เพื่อไม่แย่งเสียงกัน */
void Shutter_Beep(void)
{
    if (melody_on) return;
    Buzzer_Tone(SHUTTER_FREQ);
    shutter_off_at = HAL_GetTick() + SHUTTER_MS;
}

/* เรียกใน main loop ทุกรอบ: ปิดเสียงชัตเตอร์เมื่อครบเวลา */
void Shutter_Update(void)
{
    if (shutter_off_at == 0) return;
    if (melody_on) {                 /* เพลงเริ่มเล่น ปล่อยให้เพลงคุมเสียงแทน */
        shutter_off_at = 0;
        return;
    }
    if ((int32_t)(HAL_GetTick() - shutter_off_at) >= 0) {
        Buzzer_Tone(0);
        shutter_off_at = 0;
    }
}

void Shutter_Cancel(void)
{
    shutter_off_at = 0;
}
