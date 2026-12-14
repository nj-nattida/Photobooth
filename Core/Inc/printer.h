/**
  ******************************************************************************
  * @file           : printer.h
  * @brief          : เครื่องพิมพ์ความร้อน (ESC/POS บน USART2)
  *                   - แปลงภาพ RGB565 -> dithered 1-bit แล้วส่งพิมพ์
  *                   - จัดการ handshake สถานะกระดาษแบบ non-blocking
  ******************************************************************************
  */

#ifndef PRINTER_H
#define PRINTER_H

#include <stdint.h>
#include "frame_def.h"

/* พิมพ์ภาพเดี่ยว RGB565 ขนาด w x h (บล็อกจนส่งข้อมูลครบ) */
void Printer_PrintImage(const uint16_t *px, uint16_t w, uint16_t h);

/* พิมพ์ photo-strip ตามนิยามเฟรม fd โดยใช้รูป ph[0..2]
   คืน 1 = เริ่มพิมพ์และกำลังรอ reply (ให้เรียก Printer_CheckDone ต่อ)
   คืน 0 = พิมพ์ไม่ได้ (เช่น strip กว้างเกิน STRIP_WB_MAX) */
int  Printer_PrintStrip(const FrameDef *fd, const uint16_t *const ph[3]);

/* รายงาน/ทดสอบสถานะเครื่องพิมพ์ผ่าน UART debug */
void Printer_ReportStatus(void);
void Printer_Test(void);

/* true เมื่อการพิมพ์รอบล่าสุดได้ reply แล้ว หรือ timeout
   ใช้ polling ใน state waiting_for_print */
uint8_t Printer_CheckDone(void);

/* อ่านผลหลัง Printer_CheckDone() คืน true:
   - timed_out: 1 = ไม่ได้ reply ในเวลา PRN_TIMEOUT_MS
   - reply:     ไบต์สถานะ (bit 0x0C = กระดาษหมด) ใช้ได้เมื่อ timed_out = 0
   เรียกแล้วรีเซ็ตสถานะภายในกลับเป็น idle */
void Printer_GetResult(uint8_t *timed_out, uint8_t *reply, uint32_t *elapsed_ms);

#endif /* PRINTER_H */
