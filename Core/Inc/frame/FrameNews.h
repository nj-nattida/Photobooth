/**
 ******************************************************************************
 * @file    FrameNews.h
 * @brief   "Breaking News" photo-strip frame (384 dots wide, 3 photos)
 *          for the thermal printer. NO bitmap tables: all text is drawn at
 *          run time from a built-in 5x7 font, so the file is tiny.
 *
 *  Layout (top -> bottom), matches the reference picture:
 *      black bar  "MAD"
 *      "Breaking News"
 *      "STORY TODAY"  (striped / grey look)
 *      double line
 *      photo 1
 *      photo 2
 *      dashed line
 *      paragraph (6 lines)
 *      dashed line
 *      photo 3
 *      black box with white quote text
 *
 *  Same API as testFrame.h:  TestFrame_RenderRow(y, line, photos, dotfn)
 *  Same macros:              TF_PH_W, TF_PH_H, TF_STRIP_WB, TF_STRIP_H
 *
 *  Use: in main.c replace  #include "testFrame.h"
 *                    with  #include "FrameBreakingNEWS.h"
 *
 *  Text is stretched vertically more than horizontally (about x1.3) to
 *  compensate for this printer (about 103 dots/cm vertical, 80 horizontal).
 ******************************************************************************
 */
#ifndef FRAMENEWS_H
#define FRAMENEWS_H

#include <stdint.h>
#include <string.h>

/* ---------------- Layout (dots) ---------------- */
#define TF_STRIP_W     384U
#define TF_STRIP_WB    (TF_STRIP_W / 8U)               /* 48 bytes per row */

#define TF_PH_W        352U                            /* photo width  */
#define TF_PH_H        340U                            /* photo height (4:3 after 1.29 stretch) */
#define TF_MARGIN_X    ((TF_STRIP_W - TF_PH_W) / 2U)   /* 16 dots each side */

/* Printed photo height in dots. This printer paper comes out ~1.24x longer than the Wanted
 * frame (4.1 cm for 340 rows; target is 3.1 cm), so the photo is printed with fewer rows:
 * TF_PH_OUT_H = 340 * (3.1 / 4.1) = 257. dotfn still receives source rows 0..TF_PH_H-1. */
#define TF_PH_OUT_H    257U
#define TF_BORDER      0U                              /* black border around photo (0 = none) */

#define TF_BOX_X0      8U                              /* bars / boxes / lines start */
#define TF_BOX_X1      376U                            /* ... and end (exclusive) */

/* vertical positions (dot rows) */
#define TF_Y_BAR       6U
#define TF_BAR_H       44U
#define TF_Y_T1        62U                             /* "Breaking News"  8*5 = 40 tall */
#define TF_Y_T2        110U                            /* "STORY TODAY"    8*6 = 48 tall */
#define TF_Y_LINE1     168U                            /* thick line, 4 rows */
#define TF_Y_LINE2     176U                            /* thin line,  2 rows */
#define TF_PH0_TOP     192U
#define TF_PH1_TOP     (TF_PH0_TOP + TF_PH_OUT_H + 16U)    /* 548  */
#define TF_Y_DASH1     (TF_PH1_TOP + TF_PH_OUT_H + 16U)    /* 904  */
#define TF_Y_TEXT      (TF_Y_DASH1 + 10U)              /* paragraph start */
#define TF_TEXT_PITCH  28U                             /* 8*3 + 4 */
#define TF_PARA_LINES  6U
#define TF_Y_DASH2     (TF_Y_TEXT + TF_PARA_LINES * TF_TEXT_PITCH + 8U)
#define TF_PH2_TOP     (TF_Y_DASH2 + 16U)
#define TF_Y_BOX       (TF_PH2_TOP + TF_PH_OUT_H + 14U)
#define TF_QUOTE_LINES 7U
#define TF_BOX_H       (10U + TF_QUOTE_LINES * TF_TEXT_PITCH + 10U)
#define TF_STRIP_H     (TF_Y_BOX + TF_BOX_H + 20U)

/* ---------------- 5x7 font, ASCII 32..126 ----------------
 * 5 bytes per char = 5 columns, bit0 = top row, bit7 = descender row */
static const uint8_t TF_FONT[95][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x56,0x20,0x50},{0x00,0x08,0x07,0x03,0x00},{0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00},{0x2A,0x1C,0x7F,0x1C,0x2A},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x80,0x70,0x30,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x00,0x60,0x60,0x00},
    {0x20,0x10,0x08,0x04,0x02},{0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},
    {0x72,0x49,0x49,0x49,0x46},{0x21,0x41,0x49,0x4D,0x33},{0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x31},{0x41,0x21,0x11,0x09,0x07},
    {0x36,0x49,0x49,0x49,0x36},{0x46,0x49,0x49,0x29,0x1E},{0x00,0x00,0x14,0x00,0x00},
    {0x00,0x40,0x34,0x00,0x00},{0x00,0x08,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x59,0x09,0x06},{0x3E,0x41,0x5D,0x59,0x4E},
    {0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x41,0x3E},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x41,0x51,0x73},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x1C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},
    {0x26,0x49,0x49,0x49,0x32},{0x03,0x01,0x7F,0x01,0x03},{0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
    {0x03,0x04,0x78,0x04,0x03},{0x61,0x59,0x49,0x4D,0x43},{0x00,0x7F,0x41,0x41,0x41},
    {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x41,0x7F},{0x04,0x02,0x01,0x02,0x04},
    {0x40,0x40,0x40,0x40,0x40},{0x00,0x03,0x07,0x08,0x00},{0x20,0x54,0x54,0x78,0x40},
    {0x7F,0x28,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x28},{0x38,0x44,0x44,0x28,0x7F},
    {0x38,0x54,0x54,0x54,0x18},{0x00,0x08,0x7E,0x09,0x02},{0x18,0xA4,0xA4,0x9C,0x78},
    {0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x40,0x3D,0x00},
    {0x7F,0x10,0x28,0x44,0x00},{0x00,0x41,0x7F,0x40,0x00},{0x7C,0x04,0x78,0x04,0x78},
    {0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},{0xFC,0x18,0x24,0x24,0x18},
    {0x18,0x24,0x24,0x18,0xFC},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x24},
    {0x04,0x04,0x3F,0x44,0x24},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},
    {0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x4C,0x90,0x90,0x90,0x7C},
    {0x44,0x64,0x54,0x4C,0x44},{0x00,0x08,0x36,0x41,0x00},{0x00,0x00,0x77,0x00,0x00},
    {0x00,0x41,0x36,0x08,0x00},{0x02,0x01,0x02,0x04,0x02}
};

/* ---------------- Texts ---------------- */
static const char *const TF_PARA[TF_PARA_LINES] = {
    "In an unprecedented discovery,",
    "authorities have identified an",
    "individual whose level of",
    "cuteness has reportedly",
    "exceeded all known human",
    "safety limits."
};

static const char *const TF_QUOTE[TF_QUOTE_LINES] = {
    "\"This is unlike anything",
    "we've ever seen,\" one",
    "researcher stated. \"If this",
    "individual continues being",
    "this adorable, humanity may",
    "not survive the emotional",
    "impact.\""
};

typedef uint8_t (*TF_PhotoDotFn)(const uint16_t *photo, uint16_t x, uint16_t y);

/* ---------------- Helpers ---------------- */

/* set (on=1) or clear (on=0) one dot in the row */
static inline void TF_SetPx(uint8_t *line, uint16_t x, uint8_t on)
{
    if (x >= TF_STRIP_W) return;
    if (on) line[x >> 3] |=  (uint8_t)(0x80U >> (x & 7U));
    else    line[x >> 3] &= (uint8_t)~(0x80U >> (x & 7U));
}

/* fill x0..x1-1 black */
static inline void TF_FillSpan(uint8_t *line, uint16_t x0, uint16_t x1)
{
    for (uint16_t x = x0; x < x1; x++) TF_SetPx(line, x, 1);
}

/* Draw one pixel-row (ty) of centered text.
 * sx, sy : horizontal / vertical scale
 * mode   : 0 = black text, 1 = white text (clears dots, use on black box),
 *          2 = striped text (grey look) */
static inline void TF_Text(uint8_t *line, const char *s, uint16_t ty,
                           uint8_t sx, uint8_t sy, uint8_t mode)
{
    uint8_t r = (uint8_t)(ty / sy);                 /* font row 0..7 */
    if (r > 7U) return;
    if (mode == 2U && (ty % 3U) == 2U) return;      /* stripes */

    uint16_t n  = (uint16_t)strlen(s);
    uint16_t w  = (uint16_t)(n * 6U * sx - sx);
    uint16_t x0 = (uint16_t)((TF_STRIP_W - w) / 2U);

    for (uint16_t i = 0; i < n; i++)
    {
        char c = s[i];
        if (c < 32 || c > 126) c = '?';
        const uint8_t *g = TF_FONT[c - 32];
        for (uint8_t col = 0; col < 5U; col++)
        {
            if ((g[col] >> r) & 1U)
            {
                for (uint8_t k = 0; k < sx; k++)
                    TF_SetPx(line, (uint16_t)(x0 + (i * 6U + col) * sx + k),
                             (mode != 1U) ? 1U : 0U);
            }
        }
    }
}

/* photo index -> top row */
static inline uint16_t TF_PhotoTop(uint8_t i)
{
    return (i == 0U) ? TF_PH0_TOP : (i == 1U) ? TF_PH1_TOP : TF_PH2_TOP;
}

/* printed rows of photo i */
static inline uint16_t TF_PhotoH(uint8_t i)
{
    (void)i;
    return TF_PH_OUT_H;
}

/**
 * Render one output row (0 .. TF_STRIP_H-1) into line[TF_STRIP_WB].
 * photos[3] : pointers to the 3 captured RGB565 images
 * dotfn     : returns 1 for a black dot at (x,y) of the TF_PH_W x TF_PH_H photo
 */
static inline void TestFrame_RenderRow(uint16_t y, uint8_t *line,
                                       const uint16_t *const photos[3],
                                       TF_PhotoDotFn dotfn)
{
    memset(line, 0, TF_STRIP_WB);                   /* white background */

    /* ---- photos ---- */
    for (uint8_t i = 0; i < 3U; i++)
    {
        uint16_t top = TF_PhotoTop(i);
        if (y >= top && y < top + TF_PhotoH(i))
        {
            uint16_t py = y - top;
            uint16_t sy = (uint16_t)(((uint32_t)py * TF_PH_H) / TF_PhotoH(i)); /* source row */
            for (uint16_t px = 0; px < TF_PH_W; px++)
            {
                uint8_t dot = dotfn(photos[i], px, sy);
                if (TF_BORDER > 0U &&
                    (px < TF_BORDER || px >= TF_PH_W - TF_BORDER ||
                     py < TF_BORDER || py >= TF_PhotoH(i) - TF_BORDER))
                    dot = 1;
                if (dot) TF_SetPx(line, TF_MARGIN_X + px, 1);
            }
            return;
        }
    }

    /* ---- black bar with "MAD" ---- */
    if (y >= TF_Y_BAR && y < TF_Y_BAR + TF_BAR_H)
    {
        TF_FillSpan(line, TF_BOX_X0, TF_BOX_X1);
        uint16_t ty = y - TF_Y_BAR;
        if (ty >= 10U && ty < 34U)
            TF_Text(line, "MAD", ty - 10U, 3, 3, 1);
        return;
    }

    /* ---- "Breaking News" ---- */
    if (y >= TF_Y_T1 && y < TF_Y_T1 + 40U)
    {
        TF_Text(line, "Breaking News", y - TF_Y_T1, 4, 5, 0);
        return;
    }

    /* ---- "STORY TODAY" (striped) ---- */
    if (y >= TF_Y_T2 && y < TF_Y_T2 + 48U)
    {
        TF_Text(line, "STORY TODAY", y - TF_Y_T2, 5, 6, 2);
        return;
    }

    /* ---- double line ---- */
    if ((y >= TF_Y_LINE1 && y < TF_Y_LINE1 + 4U) ||
        (y >= TF_Y_LINE2 && y < TF_Y_LINE2 + 2U))
    {
        TF_FillSpan(line, TF_BOX_X0, TF_BOX_X1);
        return;
    }

    /* ---- dashed lines ---- */
    if ((y >= TF_Y_DASH1 && y < TF_Y_DASH1 + 2U) ||
        (y >= TF_Y_DASH2 && y < TF_Y_DASH2 + 2U))
    {
        for (uint16_t x = TF_BOX_X0; x < TF_BOX_X1; x++)
            if (((x - TF_BOX_X0) % 14U) < 8U) TF_SetPx(line, x, 1);
        return;
    }

    /* ---- paragraph ---- */
    if (y >= TF_Y_TEXT && y < TF_Y_TEXT + TF_PARA_LINES * TF_TEXT_PITCH)
    {
        uint16_t rel = y - TF_Y_TEXT;
        TF_Text(line, TF_PARA[rel / TF_TEXT_PITCH], rel % TF_TEXT_PITCH, 2, 3, 0);
        return;
    }

    /* ---- black quote box with white text ---- */
    if (y >= TF_Y_BOX && y < TF_Y_BOX + TF_BOX_H)
    {
        TF_FillSpan(line, TF_BOX_X0, TF_BOX_X1);
        uint16_t rel = y - TF_Y_BOX;
        if (rel >= 10U && rel < 10U + TF_QUOTE_LINES * TF_TEXT_PITCH)
        {
            rel -= 10U;
            TF_Text(line, TF_QUOTE[rel / TF_TEXT_PITCH], rel % TF_TEXT_PITCH, 2, 3, 1);
        }
        return;
    }

    /* gaps stay white */
}

#endif /* FRAMENEWS_H */
