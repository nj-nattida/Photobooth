/**
 ******************************************************************************
 * @file    FrameFlight.h
 * @brief   "Boarding pass" photo-strip frame (384 dots wide, 3 photos)
 *          for the thermal printer. NO bitmap tables: text, plane, heart,
 *          barcodes, QR-like block and the stamp are all drawn at run time.
 *
 *  Layout (top -> bottom), matches the reference picture:
 *      black bar  "PHOTOBOOTH"  ........  "KMITL > UR<heart>"
 *      ticket: KMITL <plane> UR<heart>, passenger info, dashed divider,
 *              stub with name / flight / gate / seat / time, barcodes, QR
 *      photo 1 / line / photo 2 / line / photo 3
 *      "Safe flight! ..." (2 lines)
 *      oval stamp "DEPARTURE APPROVED 12345"
 *
 *  Same API as testFrame.h:  TestFrame_RenderRow(y, line, photos, dotfn)
 *  Same macros:              TF_PH_W, TF_PH_H, TF_STRIP_WB, TF_STRIP_H
 *
 *  Use: in main.c replace  #include "testFrame.h"
 *                    with  #include "FrameFlight.h"
 *
 *  Text sizes are given as  wx (width per font column, in HALF dots) and
 *  sy (dots per font row). sy is bigger than wx/2 on purpose: this printer
 *  has about 103 dots/cm vertical but only 80 dots/cm horizontal.
 ******************************************************************************
 */
#ifndef FRAME_FLIGHT_H
#define FRAME_FLIGHT_H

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

#define TF_BAR_H       28U                             /* top black bar */
#define TF_TK_TOP      34U                             /* ticket area */
#define TF_TK_BOT      274U
#define TF_DIV_X       246U                            /* dashed divider (2 dots wide) */

#define TF_PH_GAP      20U
#define TF_PH0_TOP     286U
#define TF_PH1_TOP     (TF_PH0_TOP + TF_PH_OUT_H + TF_PH_GAP)
#define TF_PH2_TOP     (TF_PH1_TOP + TF_PH_OUT_H + TF_PH_GAP)

#define TF_Y_FOOT1     (TF_PH2_TOP + TF_PH_OUT_H + 18U)    /* footer text line 1 */
#define TF_Y_FOOT2     (TF_Y_FOOT1 + 32U)              /* footer text line 2 */

#define TF_STAMP_CX    192
#define TF_STAMP_RX    96
#define TF_STAMP_RY    58
#define TF_STAMP_YC    (TF_Y_FOOT2 + 24U + 14U + (uint16_t)TF_STAMP_RY)
#define TF_STRIP_H     (TF_STAMP_YC + (uint16_t)TF_STAMP_RY + 20U)

/* text flags */
#define TF_F_INV       1U      /* white text (clears dots) - use on black */
#define TF_F_BOLD      2U      /* one extra dot of width per font column  */

/* special glyph codes inside strings */
#define TF_HEART_S     "\x7F"
#define TF_ARROW_S     "\x80"

/* ---------------- 5x7 font, ASCII 32..126 + heart + arrow ----------------
 * 5 bytes per char = 5 columns, bit0 = top row, bit7 = descender row */
static const uint8_t TF_FONT[97][5] = {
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
    {0x00,0x41,0x36,0x08,0x00},{0x02,0x01,0x02,0x04,0x02},
    /* 95: heart (code 0x7F) */ {0x0E,0x1F,0x3E,0x1F,0x0E},
    /* 96: arrow (code 0x80) */ {0x08,0x08,0x08,0x2A,0x1C}
};

typedef uint8_t (*TF_PhotoDotFn)(const uint16_t *photo, uint16_t x, uint16_t y);

/* ---------------- Basic helpers ---------------- */

static inline void TF_SetPx(uint8_t *line, uint16_t x, uint8_t on)
{
    if (x >= TF_STRIP_W) return;
    if (on) line[x >> 3] |=  (uint8_t)(0x80U >> (x & 7U));
    else    line[x >> 3] &= (uint8_t)~(0x80U >> (x & 7U));
}

static inline void TF_FillSpan(uint8_t *line, uint16_t x0, uint16_t x1)
{
    for (uint16_t x = x0; x < x1; x++) TF_SetPx(line, x, 1);
}

static inline uint32_t TF_Hash(uint32_t v)
{
    v ^= v >> 16; v *= 0x7FEB352DU;
    v ^= v >> 15; v *= 0x846CA68BU;
    v ^= v >> 16;
    return v;
}

static inline const uint8_t *TF_Glyph(char c)
{
    uint8_t u = (uint8_t)c;
    if (u >= 32U && u <= 126U) return TF_FONT[u - 32U];
    if (u == 0x7FU) return TF_FONT[95];
    if (u == 0x80U) return TF_FONT[96];
    return TF_FONT['?' - 32];
}

/* width of a string in dots */
static inline uint16_t TF_TextW(const char *s, uint8_t wx)
{
    uint16_t n = (uint16_t)strlen(s);
    return (uint16_t)((n * 6U * wx) / 2U - wx / 2U);
}

/* One pixel-row (ty) of left-aligned text starting at x0.
 * wx = half-dots per font column, sy = dots per font row. */
static inline void TF_Text(uint8_t *line, const char *s, uint16_t x0, uint16_t ty,
                           uint8_t wx, uint8_t sy, uint8_t fl)
{
    uint8_t r = (uint8_t)(ty / sy);                 /* font row 0..7 */
    if (r > 7U) return;

    uint8_t  on = (fl & TF_F_INV) ? 0U : 1U;
    uint16_t n  = (uint16_t)strlen(s);

    for (uint16_t i = 0; i < n; i++)
    {
        const uint8_t *g = TF_Glyph(s[i]);
        for (uint8_t col = 0; col < 5U; col++)
        {
            if ((g[col] >> r) & 1U)
            {
                uint16_t cell = (uint16_t)(i * 6U + col);
                uint16_t xa = (uint16_t)(x0 + (cell * wx) / 2U);
                uint16_t xb = (uint16_t)(x0 + ((cell + 1U) * wx) / 2U);
                if (fl & TF_F_BOLD) xb++;
                for (uint16_t x = xa; x < xb; x++) TF_SetPx(line, x, on);
            }
        }
    }
}

/* same, but centered on the strip */
static inline void TF_TextC(uint8_t *line, const char *s, uint16_t ty,
                            uint8_t wx, uint8_t sy, uint8_t fl)
{
    uint16_t x0 = (uint16_t)((TF_STRIP_W - TF_TextW(s, wx)) / 2U);
    TF_Text(line, s, x0, ty, wx, sy, fl);
}

/* print text only if row y falls inside its block (height = 8*sy) */
#define TF_PUT(s, x, y0, wx, sy, fl)                                        \
    do { if (y >= (y0) && y < (uint16_t)((y0) + 8U * (sy)))                 \
             TF_Text(line, (s), (x), (uint16_t)(y - (y0)), (wx), (sy), (fl)); \
    } while (0)

/* ---------------- Plane icon (48 x 44 dots, nose to the right) ---------------- */
static inline uint8_t TF_PlaneDot(int32_t x, int32_t y)
{
    int32_t d = y - 22;
    if (d < 0) d = -d;

    /* fuselage with a pointed nose */
    if (d <= 3 && x >= 3 && x <= 47)
    {
        int32_t lim = 3;
        if (x > 38) lim = 3 - (x - 38) / 3;
        if (d <= lim) return 1;
    }
    /* main wings, swept back */
    if (d >= 3 && d <= 20)
    {
        int32_t t     = (d - 3) * 100 / 17;
        int32_t lead  = 30 - (16 * t) / 100;
        int32_t trail = 16 - (8 * t) / 100;
        if (x >= trail && x <= lead) return 1;
    }
    /* tail wings */
    if (d >= 3 && d <= 9)
    {
        int32_t t     = (d - 3) * 100 / 6;
        int32_t lead  = 10 - (6 * t) / 100;
        int32_t trail = 3 - (3 * t) / 100;
        if (x >= trail && x <= lead) return 1;
    }
    return 0;
}

/* ---------------- QR-like block (21x21 modules, 2 wide x 3 tall dots) ---------------- */
static inline uint8_t TF_QrModule(uint16_t mx, uint16_t my)
{
    /* three finder patterns */
    uint16_t fx = 99, fy = 99;
    if (mx < 8U  && my < 8U)  { fx = mx;        fy = my;        }
    else if (mx >= 13U && my < 8U)  { fx = mx - 13U; fy = my;        }
    else if (mx < 8U  && my >= 13U) { fx = mx;        fy = my - 13U; }

    if (fx != 99)
    {
        if (fx == 7U || fy == 7U) return 0;                       /* separator */
        if (fx == 0U || fx == 6U || fy == 0U || fy == 6U) return 1;
        if (fx >= 2U && fx <= 4U && fy >= 2U && fy <= 4U) return 1;
        return 0;
    }
    return (uint8_t)(TF_Hash((uint32_t)(my * 21U + mx) + 777U) & 1U);
}

/* ---------------- Ticket area rows (0 .. TF_TK_BOT-1) ---------------- */
#define TF_Y_ROUTE     56U      /* big "KMITL  plane  UR<heart>" (8*5 = 40 tall) */
#define TF_Y_PLANE     54U

static inline void TF_TicketRow(uint16_t y, uint8_t *line)
{
    /* top black bar */
    if (y < TF_BAR_H)
    {
        TF_FillSpan(line, 0, TF_STRIP_W);
        if (y >= 2U && y < 26U)
        {
            TF_Text(line, "PHOTOBOOTH", 100, (uint16_t)(y - 2U), 3, 3, TF_F_INV | TF_F_BOLD);
            TF_Text(line, "KMITL " TF_ARROW_S " UR" TF_HEART_S, 274, (uint16_t)(y - 2U), 3, 3,
                    TF_F_INV | TF_F_BOLD);
        }
        return;
    }

    /* dashed divider between ticket and stub */
    if (y >= TF_TK_TOP && y < TF_TK_BOT && (y % 12U) < 7U)
    {
        TF_SetPx(line, TF_DIV_X, 1);
        TF_SetPx(line, TF_DIV_X + 1U, 1);
    }

    /* big route line */
    TF_PUT("KMITL",           8, TF_Y_ROUTE, 6, 5, TF_F_BOLD);
    TF_PUT("UR" TF_HEART_S, 170, TF_Y_ROUTE, 6, 5, TF_F_BOLD);

    if (y >= TF_Y_PLANE && y < TF_Y_PLANE + 44U)
    {
        int32_t py = (int32_t)(y - TF_Y_PLANE);
        for (int32_t px = 0; px < 48; px++)
            if (TF_PlaneDot(px, py)) TF_SetPx(line, (uint16_t)(108 + px), 1);
    }

    /* left vertical barcode (x 8..28, y 118..232) */
    if (y >= 118U && y < 232U)
        if (TF_Hash((uint32_t)((y - 118U) / 2U) + 1000U) & 1U) TF_FillSpan(line, 8, 29);

    /* ---- passenger side ---- */
    TF_PUT("NAME",      44, 122, 2, 2, 0);
    TF_PUT("SARANGHAE", 44, 140, 5, 4, 0);

    TF_PUT("FLIGHT",    44, 190, 2, 2, 0);
    TF_PUT("GF 6815",   44, 208, 3, 3, 0);
    TF_PUT("GATE",     116, 190, 2, 2, 0);
    TF_PUT("15",       116, 208, 3, 3, 0);
    TF_PUT("SEAT",     144, 190, 2, 2, 0);
    TF_PUT("18A",      144, 208, 3, 3, 0);
    TF_PUT("DEPARTURE",182, 190, 2, 2, 0);
    TF_PUT("OCT 27",   182, 208, 3, 3, TF_F_BOLD);
    TF_PUT("14:00",    182, 234, 3, 3, TF_F_BOLD);

    /* ---- stub side ---- */
    TF_PUT("NAME",      254,  44, 2, 2, 0);
    TF_PUT("Nutcha",    254,  62, 3, 3, TF_F_BOLD);
    TF_PUT("Pandech",   254,  90, 3, 3, TF_F_BOLD);

    TF_PUT("FLIGHT",    254, 126, 2, 2, 0);
    TF_PUT("GF 6815",   254, 144, 3, 3, 0);

    TF_PUT("GATE",      254, 178, 2, 2, 0);
    TF_PUT("15",        254, 196, 3, 3, 0);
    TF_PUT("SEAT",      304, 178, 2, 2, 0);
    TF_PUT("18A",       304, 196, 3, 3, 0);

    TF_PUT("DEPARTURE", 254, 230, 2, 2, 0);
    TF_PUT("10:15 AM",  254, 248, 3, 3, 0);

    /* right vertical barcode (x 352..375, y 40..150) */
    if (y >= 40U && y < 150U)
        if (TF_Hash((uint32_t)((y - 40U) / 2U) + 5000U) & 1U) TF_FillSpan(line, 352, 376);

    /* QR-like block (x 334..375, y 205..267) */
    if (y >= 205U && y < 268U)
    {
        uint16_t my = (uint16_t)((y - 205U) / 3U);
        for (uint16_t mx = 0; mx < 21U; mx++)
            if (TF_QrModule(mx, my))
            {
                TF_SetPx(line, (uint16_t)(334U + mx * 2U), 1);
                TF_SetPx(line, (uint16_t)(335U + mx * 2U), 1);
            }
    }
}

/* ---------------- Stamp ---------------- */
static inline uint8_t TF_InEllipse(int32_t dx, int32_t dy, int32_t a, int32_t b)
{
    return (dx * dx * b * b + dy * dy * a * a) <= (a * a * b * b);
}

static inline void TF_StampRow(uint16_t y, uint8_t *line)
{
    int32_t dy = (int32_t)y - (int32_t)TF_STAMP_YC;

    for (int32_t x = TF_STAMP_CX - TF_STAMP_RX; x <= TF_STAMP_CX + TF_STAMP_RX; x++)
    {
        int32_t dx = x - TF_STAMP_CX;
        uint8_t ring1 = TF_InEllipse(dx, dy, 96, 58) && !TF_InEllipse(dx, dy, 93, 55);
        uint8_t ring2 = TF_InEllipse(dx, dy, 88, 50) && !TF_InEllipse(dx, dy, 86, 48);
        if (ring1 || ring2) TF_SetPx(line, (uint16_t)x, 1);
    }

    /* text inside */
    uint16_t top = (uint16_t)(TF_STAMP_YC - 32U);
    if (y >= top && y < top + 24U)
        TF_TextC(line, "DEPARTURE", (uint16_t)(y - top), 3, 3, TF_F_BOLD);
    top = (uint16_t)(TF_STAMP_YC - 6U);
    if (y >= top && y < top + 16U)
        TF_TextC(line, "APPROVED", (uint16_t)(y - top), 3, 2, 0);
    top = (uint16_t)(TF_STAMP_YC + 12U);
    if (y >= top && y < top + 24U)
        TF_TextC(line, "12345", (uint16_t)(y - top), 4, 3, TF_F_BOLD);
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

    /* ---- ticket (top bar + boarding pass) ---- */
    if (y < TF_TK_BOT)
    {
        TF_TicketRow(y, line);
        return;
    }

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
                if (dot) TF_SetPx(line, (uint16_t)(TF_MARGIN_X + px), 1);
            }
            return;
        }
    }

    /* ---- thin separator lines between photos ---- */
    if (y == TF_PH0_TOP + TF_PH_OUT_H + TF_PH_GAP / 2U ||
        y == TF_PH1_TOP + TF_PH_OUT_H + TF_PH_GAP / 2U)
    {
        TF_FillSpan(line, 0, TF_STRIP_W);
        return;
    }

    /* ---- footer text ---- */
    if (y >= TF_Y_FOOT1 && y < TF_Y_FOOT1 + 24U)
    {
        TF_TextC(line, "Safe flight! Wishing you a smooth journey",
                 (uint16_t)(y - TF_Y_FOOT1), 3, 3, 0);
        return;
    }
    if (y >= TF_Y_FOOT2 && y < TF_Y_FOOT2 + 24U)
    {
        TF_TextC(line, "and a safe landing. Enjoy your trip!",
                 (uint16_t)(y - TF_Y_FOOT2), 3, 3, 0);
        return;
    }

    /* ---- stamp ---- */
    if (y + (uint16_t)TF_STAMP_RY >= TF_STAMP_YC &&
        y <= TF_STAMP_YC + (uint16_t)TF_STAMP_RY)
    {
        TF_StampRow(y, line);
        return;
    }

    /* gaps stay white */
}

#endif /* FRAME_FLIGHT_H */
