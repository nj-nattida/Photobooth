/**
  ******************************************************************************
  * @file           : app_state.h
  * @brief          : state machine ของแอป (idle -> capture -> select -> print)
  *                   รวม prototype ของ state function, ตาราง state_list,
  *                   และ extern ของ global ที่แชร์ระหว่าง states.c / main.c / ISR
  ******************************************************************************
  */

#ifndef APP_STATE_H
#define APP_STATE_H

#include <stdint.h>
#include "stm32f7xx_hal.h"
#include "app_config.h"

/* ================== ตาราง state machine ================== */
typedef void (*StateFunction)(void);

struct State
{
    StateFunction do_state;
};

extern struct State state_list[9];

/* state ปัจจุบัน (main loop เรียก state_list[currentstate].do_state()) */
extern int currentstate;

/* ================== global ที่แชร์กับ ISR / main ================== */
/* buffer ภาพดิบจากกล้อง (DCMI DMA เขียน, state/ISR อ่าน) */
extern uint16_t CameraBuffer[CAM_WIDTH * CAM_HEIGHT];
extern volatile uint8_t frame_ready;    /* DCMI frame event ตั้งเป็น 1 */
extern volatile uint8_t capture_busy;   /* 1 = DMA กำลังจับภาพอยู่ */
extern volatile uint8_t lcd_busy;

/* ตัวนับ tick จาก SysTick (นิยามใน main.c) ใช้ debounce ปุ่ม */
extern uint32_t SysTicks;
/* ปุ่ม EXTI (นิยามใน main.c) ถูกตั้งใน HAL_GPIO_EXTI_Callback */
extern volatile uint8_t button_pressed;

/* ================== state functions ================== */
void do_idle(void);
void do_start(void);
void do_image(void);
void do_image_selected(void);
void do_frame_selected(void);
void do_frame_selected_update(void);
void do_waiting_for_print(void);
void do_print(void);
void do_image_selected_update(void);

#endif /* APP_STATE_H */
