/**
  ******************************************************************************
  * @file           : app_config.h
  * @brief          : ค่าคงที่ของแอปพลิเคชัน (สี, พิกัด UI, โน้ตเพลง, ขนาดกล้อง,
  *                   พารามิเตอร์เครื่องพิมพ์, debounce ฯลฯ)
  *                   แยกออกจาก main.c เพื่อให้จัดระเบียบและ reuse ข้ามโมดูลได้
  ******************************************************************************
  */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

/* ================== State machine ================== */
#define idle                  0
#define start_                1
#define image                 2
#define image_selected        3
#define frame_selected        4
#define frame_selected_update 5
#define waiting_for_print     6
#define print                 7
#define image_selected_update 8

/* ================== สี (RGB565) ================== */
#define COL_BLACK  0x0000
#define COL_WHITE  0xFFFF
#define COL_GRAY   0xCE79   /* selected-number highlight */
#define COL_RED    0xEB2C   /* PREVIOUS */
#define COL_YELLOW 0xEE4D   /* SELECT */
#define COL_BLUE   0x3A58   /* NEXT */

#define RGB565(r, g, b) \
    ((((r) & 0xF8) << 8) | \
     (((g) & 0xFC) << 3) | \
     ((b) >> 3))

/* ================== เฟรม ================== */
#define num_of_frames 6

/* แถวตัวเลขเลือกเฟรม */
#define NUM_ROW_Y   75      /* vertical center of the number row */
#define NUM_X0      48      /* center of first number */
#define NUM_STEP    45      /* spacing between numbers */
#define HILITE_R    20

/* ================== เลือกรูป ================== */
#define NUM_PHOTOS 6

#define PHOTO_X       60
#define PHOTO_Y       10
#define PHOTO_W       240
#define PHOTO_H       180

#define PHOTO_NUM_X   27
#define PHOTO_NUM_Y0  30
#define PHOTO_NUM_STEP_Y 35
#define PHOTO_NUM_R   17

#define PROMPT_SELECT_X    85
#define PROMPT_SELECT_Y    212
#define PROMPT_CONFIRM_X1  50
#define PROMPT_CONFIRM_Y1  202
#define PROMPT_CONFIRM_X2  112
#define PROMPT_CONFIRM_Y2  220

/* ================== จอ LCD ================== */
#define LCD_W 320
#define LCD_H 240

/* ================== กล้อง (OV5640) ================== */
#define OV5640_ADDR       0x78U
#define CAM_WIDTH         160U
#define CAM_HEIGHT        120U
#define CAM_BPP           2U
#define PRINT_OUT_W 	  384U

#define CAM_SIZE_BYTES    (CAM_WIDTH * CAM_HEIGHT * CAM_BPP)
#define CAM_SIZE_WORDS    (CAM_SIZE_BYTES / 4U)


/* ================== เครื่องพิมพ์ ================== */
#define PRN_TIMEOUT_MS 20000

#define PRINT_SWAP          0    /* try 0 if the printed tones look wrong */
#define PRINT_BRIGHTNESS    10    /* 0..80 extra brightness; higher = darker print */
#define PRINT_CONTRAST_X100 120  /* 100 = off, 150 = x1.5 contrast */
#define PRINT_SHADOW_LIFT   0    /* 1 = lift the dark tones (less shadow) */
#define PRINT_GAMMA_X100    70   /* 100 = off, lower = brighter midtones */
#define PRINT_LINE_DELAY_MS 2    /* delay after each row; raise if the print is skewed */

/* ================== ปรับความคมภาพบนจอ TFT ================== */
#define DISP_CONTRAST_X100  115  /* 100 = off, สูงขึ้น = คอนทราสต์จัดขึ้น (คมขึ้น) */
#define DISP_BRIGHTNESS     0    /* -40..40 ปรับความสว่างก่อนทำคอนทราสต์ */

#define STRIP_WB_MAX 64          /* >= ค่า strip_wb ที่ใหญ่สุดของทุกเฟรม */

/* ================== Buzzer ================== */
#define BUZ_CLK   108000000U

#define SHUTTER_FREQ   2000U     /* ความถี่เสียงชัตเตอร์ (Hz) */
#define SHUTTER_MS     120U      /* ความยาวเสียง (ms) */

/* ================== โน้ตเพลง ================== */
#define REST     0
#define NOTE_C3   131
#define NOTE_CS3  139
#define NOTE_D3   147
#define NOTE_DS3  156
#define NOTE_E3   165
#define NOTE_F3   175
#define NOTE_FS3  185
#define NOTE_G3   196
#define NOTE_GS3  208
#define NOTE_A3   220
#define NOTE_AS3  233
#define NOTE_B3   247

#define NOTE_C4   262
#define NOTE_CS4  277
#define NOTE_D4   294
#define NOTE_DS4  311
#define NOTE_E4   330
#define NOTE_F4   349
#define NOTE_FS4  370
#define NOTE_G4   392
#define NOTE_GS4  415
#define NOTE_A4   440
#define NOTE_AS4  466
#define NOTE_B4   494

#define NOTE_C5   523
#define NOTE_CS5  554
#define NOTE_D5   587
#define NOTE_DS5  622
#define NOTE_E5   659
#define NOTE_F5   698
#define NOTE_FS5  740
#define NOTE_G5   784
#define NOTE_GS5  831
#define NOTE_A5   880
#define NOTE_AS5  932
#define NOTE_B5   988

#define NOTE_C6   1047
#define NOTE_CS6  1109
#define NOTE_D6   1175
#define NOTE_DS6  1245
#define NOTE_E6   1319
#define NOTE_F6   1397
#define NOTE_FS6  1480
#define NOTE_G6   1568
#define NOTE_GS6  1661
#define NOTE_A6   1760
#define NOTE_AS6  1865
#define NOTE_B6   1976

#define NOTE_C7   2093
#define NOTE_CS7  2217
#define NOTE_D7   2349
#define NOTE_DS7  2489
#define NOTE_E7   2637
#define NOTE_F7   2794
#define NOTE_FS7  2960
#define NOTE_G7   3136
#define NOTE_GS7  3322
#define NOTE_A7   3520
#define NOTE_AS7  3729
#define NOTE_B7   3951

#endif /* APP_CONFIG_H */
