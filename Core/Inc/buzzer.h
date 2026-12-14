/**
  ******************************************************************************
  * @file           : buzzer.h
  * @brief          : บัซเซอร์ (PWM บน TIM2), เล่นเพลง และเสียงชัตเตอร์
  *                   แบบ non-blocking ต้องเรียก *_Update() ใน main loop
  ******************************************************************************
  */

#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>

/* เล่นเสียงความถี่ freq (Hz); freq = 0 คือเงียบ */
void Buzzer_Tone(uint16_t freq);
void Buzzer_Silence(void);

/* เพลงพื้นหลัง (วนซ้ำ) */
void Melody_Start(void);
void Melody_Stop(void);
void Melody_Update(void);   /* เรียกทุกรอบ loop เพื่อเดินโน้ตถัดไป */

/* เสียงชัตเตอร์ตอนถ่ายรูป (non-blocking) */
void Shutter_Beep(void);
void Shutter_Update(void);  /* เรียกทุกรอบ loop เพื่อปิดเสียงเมื่อครบเวลา */
void Shutter_Cancel(void);  /* ยกเลิกเสียงชัตเตอร์ที่ค้างอยู่ทันที */

/* คืนสถานะว่ากำลังเล่นเพลงอยู่หรือไม่ (เผื่อโมดูลอื่นเช็ค) */
uint8_t Melody_IsPlaying(void);

#endif /* BUZZER_H */
