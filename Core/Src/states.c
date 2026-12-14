/**
  ******************************************************************************
  * @file           : states.c
  * @brief          : state machine ของแอป + ISR กล้อง (ย้ายมาจาก main.c)
  ******************************************************************************
  */

#include "app_state.h"
#include "app_config.h"
#include "frame_def.h"
#include "applog.h"
#include "buzzer.h"
#include "printer.h"
#include "display.h"
#include "dcmi.h"
#include "usart.h"
#include "logo.h"
#include "welcome_img.h"
#include "ILI9341_STM32_Driver.h"
#include "ILI9341_GFX.h"
#include <string.h>
#include <stdio.h>

/* ================== ปุ่ม ================== */
static GPIO_TypeDef *GpioButtonR = GPIOF;
static uint16_t PinButtonR = GPIO_PIN_10;

static GPIO_TypeDef *GpioButtonY = GPIOF;
static uint16_t PinButtonY = GPIO_PIN_2;

static GPIO_TypeDef *GpioButtonB = GPIOF;
static uint16_t PinButtonB = GPIO_PIN_1;

static GPIO_TypeDef *GpioButtonG = GPIOF;
static uint16_t PinButtonG = GPIO_PIN_0;

/* ================== global ที่แชร์ (ตรงกับ app_state.h) ================== */
int currentstate = idle;

__attribute__((aligned(32)))
uint16_t CameraBuffer[CAM_WIDTH * CAM_HEIGHT];
volatile uint8_t frame_ready = 0;
volatile uint8_t capture_busy = 0;
volatile uint8_t lcd_busy = 0;

/* ================== state ภายใน ================== */
static uint16_t FrameBuffer[6][CAM_WIDTH * CAM_HEIGHT];
static uint16_t Photos[3][CAM_WIDTH * CAM_HEIGHT];   /* ~115 KB */

/* FrameDef นิยามใน frame0.c .. frame5.c */
extern const FrameDef frame0_def;
extern const FrameDef frame1_def;
extern const FrameDef frame2_def;
extern const FrameDef frame3_def;
extern const FrameDef frame4_def;
extern const FrameDef frame5_def;

static const FrameDef *const frame_defs[num_of_frames] = {
    &frame0_def, &frame1_def, &frame2_def,
    &frame3_def, &frame4_def, &frame5_def
};

static volatile uint8_t frame_number_selected = 0;   /* 0..5, shown as 1..6 */

static int  count = 0;                                /* รูปที่กำลังดู */
static int  photo[NUM_PHOTOS] = {-1,-1,-1,-1,-1,-1};  /* 1 = เลือกแล้ว */
static int  pick = 0;                                 /* จำนวนที่ยังเลือกได้ */
static uint8_t pR = 1, pB = 1, pY = 1, pG = 1;        /* 1 = pull-up */
static int num_photo_use[num_of_frames] = {1,1,1,3,3,3};

static uint8_t snap_requested;
static uint32_t freeze_until;
static uint8_t count_image = 0;

static uint32_t LastDebounceTime = 0;
static uint32_t DebounceDelay = 50;
static uint8_t BtnState;
static uint8_t LastBtnState = 0;
static uint8_t TempBtnReading;
static uint32_t t_countdown = 0;
static uint8_t timer_initialized = 0;
static uint8_t t0 = 0;
static uint8_t idle_drawn = 0;

static uint8_t prev_r = 1, prev_b = 1;   /* 1 = released (pull-up) */

/* ================== ISR callbacks กล้อง ================== */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM3 && !capture_busy && !lcd_busy &&
        currentstate != image)               /* take_pics() คุม DMA เองตอนอยู่ state image */
    {
        capture_busy = 1;
        HAL_DCMI_Start_DMA(&hdcmi,
                           DCMI_MODE_SNAPSHOT,
                           (uint32_t)CameraBuffer,
                           CAM_SIZE_WORDS);
    }
}

void HAL_DCMI_FrameEventCallback(DCMI_HandleTypeDef *hdcmi)
{
    if (hdcmi->Instance == DCMI)
    {
        capture_busy = 0;
        frame_ready = 1;
    }
}

/* ================== helpers ================== */
static void CheckButton(void)
{
    TempBtnReading = HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_0);

    if (TempBtnReading != LastBtnState)
    {
        LastDebounceTime = SysTicks;
    }

    if ((SysTicks - LastDebounceTime) > DebounceDelay)
    {
        if (TempBtnReading != BtnState)
        {
            BtnState = TempBtnReading;

            if (BtnState == GPIO_PIN_RESET)
            {
                button_pressed = 1;
            }
        }
    }

    LastBtnState = TempBtnReading;
}

static void draw_frame_numbers(void)
{
    // clear the row
    ILI9341_Draw_Filled_Rectangle_Coord(0, NUM_ROW_Y - HILITE_R - 2,
                                        319, NUM_ROW_Y + HILITE_R + 2, COL_WHITE);

    for (uint8_t i = 0; i < num_of_frames; i++) {
        uint16_t cx = NUM_X0 + i * NUM_STEP;
        uint16_t bg = COL_WHITE;
        char s[2] = { '1' + i, '\0' };

        if (i == frame_number_selected) {
            ILI9341_Draw_Filled_Circle(cx, NUM_ROW_Y, HILITE_R, COL_GRAY);
            bg = COL_GRAY;                      // text background matches the circle
        }
        // size 2 -> about 12x16 px per character
        ILI9341_Draw_Text(s, cx - 6, NUM_ROW_Y - 8, COL_BLACK, 2, bg);
    }
}

static void draw_photo_controls(void)
{
    // Clear the left number column and the area under the image.
    ILI9341_Draw_Filled_Rectangle_Coord(0, 0, PHOTO_X - 1, 239, WHITE);

    ILI9341_Draw_Filled_Rectangle_Coord(PHOTO_X, PHOTO_Y + PHOTO_H, 319, 239, WHITE);

    for (uint8_t i = 0; i < NUM_PHOTOS; i++)
    {
        uint16_t cy =
            PHOTO_NUM_Y0 + i * PHOTO_NUM_STEP_Y;

        char text[2] = {
            '1' + i,
            '\0'
        };

        // Selected photo: green filled circle.
        if (photo[i] == 1)
        {
            ILI9341_Draw_Filled_Circle(PHOTO_NUM_X, cy, PHOTO_NUM_R, GREEN);
        }

        // Current photo: black border.
        if (i == count)
        {
            ILI9341_Draw_Hollow_Circle(PHOTO_NUM_X, cy, PHOTO_NUM_R, BLACK);
        }

        uint16_t text_bg =
            (photo[i] == 1) ? GREEN : WHITE;

        ILI9341_Draw_Text(text, PHOTO_NUM_X - 6, cy - 8, BLACK, 2, text_bg);
    }

    if (pick == 0)
    {
        // Selection is complete.
        ILI9341_Draw_Text(
            "Press green button",
            PROMPT_CONFIRM_X1,
            PROMPT_CONFIRM_Y1,
            BLACK,
            2,
            WHITE);

        ILI9341_Draw_Text(
            "to confirm",
            PROMPT_CONFIRM_X2,
            PROMPT_CONFIRM_Y2,
            BLACK,
            2,
            WHITE);
    }
    else
    {
        char prompt[24];

        snprintf(prompt,
                 sizeof(prompt),
                 "Select %d image%s",
                 pick,
                 (pick == 1) ? "" : "s");

        ILI9341_Draw_Text(
            prompt,
            PROMPT_SELECT_X,
            PROMPT_SELECT_Y,
            BLACK,
            2,
            WHITE);
    }
}

static void show_current_photo(void)
{
    TFT_DrawCamera_Scaled(
        PHOTO_X,
        PHOTO_Y,
        PHOTO_W,
        PHOTO_H,
        FrameBuffer[count]
    );

    // The currently displayed photo always has a black border.
    ILI9341_Draw_Hollow_Rectangle_Coord(
        PHOTO_X,
        PHOTO_Y,
        PHOTO_X + PHOTO_W - 1,
        PHOTO_Y + PHOTO_H - 1,
        BLACK
    );

    draw_photo_controls();
}

static void take_pics(void)
{
    uint32_t now = HAL_GetTick();
    if (!timer_initialized)
        {
            t_countdown = now;
            t0 = now;
            timer_initialized = 1;
        }
    // Request photo after 3 seconds
    if (!snap_requested &&
        (now - t_countdown >= 5000))
    {
        snap_requested = 1;
        t_countdown = now;
    }

    if (frame_ready)
    {
        frame_ready = 0;

        if (snap_requested)
        {
            snap_requested = 0;

            memcpy(FrameBuffer[count_image],
                   CameraBuffer,
                   CAM_SIZE_BYTES);

            TFT_DrawCamera(0, 0, CAM_WIDTH,
                           CAM_HEIGHT,
                           FrameBuffer[count_image]);

            count_image++;
            Log3("[cam] captured %d\r\n", count_image);

            Shutter_Beep();                 /* เสียงชัตเตอร์ตอนถ่ายสำเร็จ */

            // Wait briefly before next capture
            freeze_until = HAL_GetTick() + 100;
        }
        else
        {
            TFT_DrawCamera(0, 0, CAM_WIDTH, CAM_HEIGHT, CameraBuffer);

            uint32_t elapsed = now - t_countdown;
            if (elapsed < 5000) {
                TFT_DrawCountdown(5 - elapsed / 1000);
            }

            capture_busy = 1;
            t0 = HAL_GetTick();
            HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_SNAPSHOT,
                               (uint32_t)CameraBuffer, CAM_SIZE_WORDS);
        }
    }
    else if (freeze_until &&
             (int32_t)(HAL_GetTick() - freeze_until) >= 0)
    {
        freeze_until = 0;
        capture_busy = 1;
        t0 = HAL_GetTick();

        HAL_DCMI_Start_DMA(
            &hdcmi,
            DCMI_MODE_SNAPSHOT,
            (uint32_t)CameraBuffer,
            CAM_SIZE_WORDS
        );
    }
    else if (!freeze_until && capture_busy &&
             (HAL_GetTick() - t0 > 2000))
    {
        HAL_DCMI_Stop(&hdcmi);

        capture_busy = 1;
        t0 = HAL_GetTick();

        HAL_DCMI_Start_DMA(
            &hdcmi,
            DCMI_MODE_SNAPSHOT,
            (uint32_t)CameraBuffer,
            CAM_SIZE_WORDS
        );
    }
}

/* ================== state functions ================== */
void do_idle(void)
{
    currentstate = idle;

    if (!idle_drawn) {
        HAL_UART_Transmit(&huart3, (uint8_t *)"idle\r\n", 6, 100);
        ILI9341_Draw_Image((const char*)welcome_img, SCREEN_HORIZONTAL_1);
        idle_drawn = 1;
        BtnState = GPIO_PIN_SET;       /* กันปุ่มค้างจาก state ก่อนหน้า */
        LastBtnState = GPIO_PIN_SET;
    }

    TempBtnReading = HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_0);
    if (TempBtnReading != LastBtnState) {
        LastDebounceTime = SysTicks;
    }
    if ((SysTicks - LastDebounceTime) > DebounceDelay) {
        if (TempBtnReading != BtnState) {
            BtnState = TempBtnReading;
            if (BtnState == GPIO_PIN_RESET) {
                HAL_UART_Transmit(&huart3, (uint8_t *)"start\r\n", 7, 1000);
                ILI9341_Fill_Screen(WHITE);
                idle_drawn = 0;
                currentstate = image;
            }
        }
    }
    LastBtnState = TempBtnReading;
}

void do_start(void)
{
    currentstate = start_;
    TempBtnReading = HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_0); // read the state of the switch into a local variable:
    if(TempBtnReading != LastBtnState) // If the switch changed, due to noise or pressing:
    {
        LastDebounceTime = SysTicks; // reset the debouncing timer
    }
    if((SysTicks - LastDebounceTime) > DebounceDelay)
    {
        if(TempBtnReading != BtnState)
        {
            BtnState = TempBtnReading;
            if(BtnState == GPIO_PIN_RESET)
            {
                currentstate = image;
            }
        }
    }
    LastBtnState = TempBtnReading;
}

void do_image(void)
{
    currentstate = image;
    count_image = 0;

    /* เริ่ม session ใหม่ให้สะอาด */
    HAL_DCMI_Stop(&hdcmi);
    snap_requested = 0;
    freeze_until   = 0;
    frame_ready    = 0;
    capture_busy   = 1;
    t0 = HAL_GetTick();
    HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_SNAPSHOT,
                       (uint32_t)CameraBuffer, CAM_SIZE_WORDS);

    t_countdown = HAL_GetTick();
    timer_initialized = 1;

    while (count_image < 6)
    {
        CheckButton();

        if (button_pressed)
        {
            button_pressed = 0;
            t_countdown = HAL_GetTick();
            snap_requested = 1;
        }


        take_pics();
        Shutter_Update();           /* ปิดเสียงชัตเตอร์เมื่อครบเวลา ระหว่างลูปถ่าย */
    }

    Buzzer_Tone(0);                 /* กันเสียงค้างหลังถ่ายครบ 6 รูป */
    Shutter_Cancel();

    /* ครบ 6 รูปแล้ว: หยุด DMA ที่อาจยังค้างอยู่ */
    HAL_DCMI_Stop(&hdcmi);
    capture_busy = 0;
    frame_ready  = 0;
    snap_requested = 0;
    freeze_until = 0;
    timer_initialized = 0;       /* ให้ take_pics() init เวลาใหม่รอบหน้า */

    currentstate = frame_selected;
}

// Call ONCE when entering this screen
void do_frame_selected(void)
{
	currentstate = frame_selected;

	frame_number_selected = 0;

    ILI9341_Fill_Screen(COL_WHITE);

    ILI9341_Draw_Text("Choose Your Frame", 58, 15, COL_BLACK, 2, COL_WHITE);
    draw_frame_numbers();
    ILI9341_Draw_Text("Press Button", 88, 110, COL_BLACK, 2, COL_WHITE);

    ILI9341_Draw_Filled_Circle(104, 145, 8, COL_RED);
    ILI9341_Draw_Filled_Circle(160, 145, 8, COL_YELLOW);
    ILI9341_Draw_Filled_Circle(216, 145, 8, COL_BLUE);

    ILI9341_Draw_Text("PREVIOUS", 80,  160, COL_BLACK, 1, COL_WHITE);
    ILI9341_Draw_Text("SELECT",   142, 160, COL_BLACK, 1, COL_WHITE);
    ILI9341_Draw_Text("NEXT",     204, 160, COL_BLACK, 1, COL_WHITE);

    ILI9341_Draw_Image_At((const uint8_t*)logo, (320 - 85) / 2, 200, 85, 27);

    prev_r = prev_b = 1;

    currentstate = frame_selected_update;
}

void do_frame_selected_update(void)
{
	currentstate = frame_selected_update;

    // PREVIOUS
	if (HAL_GPIO_ReadPin(GpioButtonR, PinButtonR) == GPIO_PIN_RESET ) {
		frame_number_selected =
			(frame_number_selected + num_of_frames - 1) % num_of_frames;
		draw_frame_numbers();
		HAL_UART_Transmit(&huart3, (uint8_t *)"R\r\n", 3, 100);
		while (HAL_GPIO_ReadPin(GpioButtonR, PinButtonR) == GPIO_PIN_RESET) { }
	}

    // NEXT
    if (HAL_GPIO_ReadPin(GpioButtonB, PinButtonB) == GPIO_PIN_RESET) {
		frame_number_selected =
			(frame_number_selected + 1) % num_of_frames;
		draw_frame_numbers();
		HAL_UART_Transmit(&huart3, (uint8_t *)"B\r\n", 3, 1000);
		while (HAL_GPIO_ReadPin(GpioButtonB, PinButtonB) == GPIO_PIN_RESET) { }
    }

    // SELECT
    if (HAL_GPIO_ReadPin(GpioButtonY, PinButtonY) == GPIO_PIN_RESET) {
		currentstate = image_selected;
		while (HAL_GPIO_ReadPin(GpioButtonY, PinButtonY) == GPIO_PIN_RESET) { }
	}

}

void do_image_selected(void)
{
    currentstate = image_selected;

    const char *str = "image_selected\r\n";
    HAL_UART_Transmit(&huart3, (uint8_t *)str, strlen(str), 100);

    count = 0;
    pick  = num_photo_use[frame_number_selected];
    for (int i = 0; i < NUM_PHOTOS; i++) photo[i] = -1;
    pR = pB = pY = pG = 1;

    ILI9341_Fill_Screen(WHITE);

    show_current_photo();

    currentstate = image_selected_update;
}

void do_image_selected_update(void)
{
	currentstate = image_selected_update;

    // PREVIOUS
	if (HAL_GPIO_ReadPin(GpioButtonR, PinButtonR) == GPIO_PIN_RESET) {
		count = (count + NUM_PHOTOS - 1) % NUM_PHOTOS;
		HAL_UART_Transmit(&huart3, (uint8_t *)"R\r\n", 3, 100);
		show_current_photo();
		while (HAL_GPIO_ReadPin(GpioButtonR, PinButtonR) == GPIO_PIN_RESET) { }
	}

    // NEXT
	if (HAL_GPIO_ReadPin(GpioButtonB, PinButtonB) == GPIO_PIN_RESET) {
		count = (count + 1) % NUM_PHOTOS;
		HAL_UART_Transmit(&huart3, (uint8_t *)"B\r\n", 3, 100);
		show_current_photo();
		while (HAL_GPIO_ReadPin(GpioButtonB, PinButtonB) == GPIO_PIN_RESET) { }
	}

    // SELECT/UNSELECT
	if (HAL_GPIO_ReadPin(GpioButtonY, PinButtonY) == GPIO_PIN_RESET) {
		char msg[20];
		if (photo[count] == -1) {
			if (pick > 0) {
				photo[count] = 1;
				pick--;
				snprintf(msg, sizeof(msg), "Select pick=%d\r\n", pick);
				HAL_UART_Transmit(&huart3, (uint8_t *)msg, strlen(msg), 100);
			}
		} else {
			photo[count] = -1;
			pick++;
			snprintf(msg, sizeof(msg), "Unselect pick=%d\r\n", pick);
			HAL_UART_Transmit(&huart3, (uint8_t *)msg, strlen(msg), 100);
		}
		show_current_photo();
		while (HAL_GPIO_ReadPin(GpioButtonY, PinButtonY) == GPIO_PIN_RESET) { }
	}


    // CONFIRM
	if (HAL_GPIO_ReadPin(GpioButtonG, PinButtonG) == GPIO_PIN_RESET) {
		if (pick == 0) {
			HAL_UART_Transmit(&huart3, (uint8_t *)"Confirm\r\n", 9, 100);
			currentstate = print;
		}
		while (HAL_GPIO_ReadPin(GpioButtonG, PinButtonG) == GPIO_PIN_RESET) { }
	}
}

void do_print(void)
{
    currentstate = print;
    Melody_Start();                 /* เริ่มเล่นเพลงตอนปริ้น */

    ILI9341_Fill_Screen(COL_WHITE);
    ILI9341_Draw_Text("Printing...", 90, 110, COL_BLACK, 2, COL_WHITE);

    int want = num_photo_use[frame_number_selected];
    if (want > 3) want = 3;

    int n = 0;

    for (int i = 0; i < NUM_PHOTOS && n < want; i++)
    {
        if (photo[i] != 1) continue;

        for (int k = 0; k < CAM_WIDTH * CAM_HEIGHT; k++)
        {
#if PRINT_SWAP
            Photos[n][k] = __REV16(FrameBuffer[i][k]);
#else
            Photos[n][k] = FrameBuffer[i][k];
#endif
        }
        Log3("[print] photo %d -> slot %d\r\n", i + 1, n);
        n++;
    }

    if (n == 0)
    {
        Log3("[print] no photo selected\r\n");
        currentstate = idle;
        return;
    }

    for (int m = n; m < 3; m++)                  /* ช่องที่เหลือใช้รูปสุดท้ายซ้ำ */
        memcpy(Photos[m], Photos[n - 1], sizeof(Photos[0]));

    const FrameDef *fd = frame_defs[frame_number_selected];
    const uint16_t *const ph[3] = { Photos[0], Photos[1], Photos[2] };

    if (!Printer_PrintStrip(fd, ph))
    {
        currentstate = idle;                     /* พิมพ์ไม่ได้ ไม่ต้องรอ reply */
        return;
    }

    currentstate = waiting_for_print;
    Melody_Stop();
}

void do_waiting_for_print(void)
{
    currentstate = waiting_for_print;
    if (!Printer_CheckDone()) return;

    uint8_t  timed_out, reply;
    uint32_t elapsed;
    Printer_GetResult(&timed_out, &reply, &elapsed);

    if (timed_out) {
        Log3("[print] TIMEOUT (%d ms) no reply\r\n", PRN_TIMEOUT_MS);
        ILI9341_Fill_Screen(COL_WHITE);
        ILI9341_Draw_Text("Printer no reply", 60, 110, COL_BLACK, 2, COL_WHITE);
    } else {
        Log3("[print] reply=0x%02X (%s) after %lu ms\r\n", reply,
             (reply & 0x0C) ? "NO PAPER" : "paper OK",
             (unsigned long)elapsed);
        ILI9341_Fill_Screen(COL_WHITE);
        if (reply & 0x0C)
            ILI9341_Draw_Text("Out of paper", 80, 110, COL_BLACK, 2, COL_WHITE);
        else
            ILI9341_Draw_Text("Done!", 120, 110, COL_BLACK, 2, COL_WHITE);
    }

    HAL_Delay(1500);
    currentstate = idle;
}

/* ================== ตาราง state ================== */
struct State state_list[9] =
{
    {do_idle},
    {do_start},
    {do_image},
    {do_image_selected},
    {do_frame_selected},
    {do_frame_selected_update},
    {do_waiting_for_print},
    {do_print},
    {do_image_selected_update}
};
