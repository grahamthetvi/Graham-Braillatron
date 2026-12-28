/*
 * Geometry of the printer-only embosser: twin octagon wheels, one press, and
 * tractor-fed 11 in sheets.
 *
 * print_contract.h still holds what both products share (the BRF table, cell
 * pitch, line advance, job states). Its Row A / Row B masks, its 2.5 mm offset
 * and its 33-line page describe the notetaker's six-punch head. Do not use
 * those here.
 *
 * How the wheels share a line:
 *
 *   Wheel A makes the left column of a cell (dots 1, 2, 3) and sits half the
 *   wheel spacing left of the carriage centre. Wheel B makes the right column
 *   (dots 4, 5, 6) and sits the same distance right of it. The carriage prints
 *   left to right, so wheel B reaches each cell first.
 *
 *                          version 3                 version 2
 *   Wheel spacing          8 x 6.0 + 2.5 = 50.5 mm   4 x 6.0 + 2.5 = 26.5 mm
 *   Extra carriage travel  50.5 - 2.5 = 48.0 mm      26.5 - 2.5 = 24.0 mm
 *   Left column waits      exactly 8 cells           exactly 4 cells
 *
 * So the RIGHT column is pressed at once and the LEFT column waits. Because the
 * wait is a whole number of cells, one press at each stop does both wheels.
 */

#ifndef BRAILLATRON_EMBOSSER_HEAD_H
#define BRAILLATRON_EMBOSSER_HEAD_H

#include "print_contract.h"

/*
 * Which machine this is built for. Version 3 unless the build says otherwise:
 * make EMBOSSER_VERSION=2. A program for one must never run on the other.
 */
#ifndef EMBOSSER_VERSION
#define EMBOSSER_VERSION 3
#endif
#if EMBOSSER_VERSION != 2 && EMBOSSER_VERSION != 3
#error "EMBOSSER_VERSION must be 2 or 3"
#endif

#define EMBOSSER_COLUMN_PITCH_UM     2500
#if EMBOSSER_VERSION == 2
#define EMBOSSER_WHEEL_SPACING_UM   26500
#else
#define EMBOSSER_WHEEL_SPACING_UM   50500
#endif

#define EMBOSSER_LEFT_DELAY_UM  (EMBOSSER_WHEEL_SPACING_UM - EMBOSSER_COLUMN_PITCH_UM)
#define EMBOSSER_LEFT_DELAY_CELLS (EMBOSSER_LEFT_DELAY_UM / BRAILLATRON_CELL_PITCH_UM)

/* A column pattern is 0..7: bit 0 top dot, bit 1 middle dot, bit 2 bottom dot. */
#define EMBOSSER_LEFT_COLUMN(mask)  ((uint8_t)((mask) & 0x07u))         /* dots 1, 2, 3 */
#define EMBOSSER_RIGHT_COLUMN(mask) ((uint8_t)(((mask) >> 3) & 0x07u))  /* dots 4, 5, 6 */

/*
 * Version 3: 33 cells need 32 x 6 + 48 = 240 mm, which is all of this travel.
 * It is the least that works, so the real rail must allow a little more.
 * Version 2: 32 x 6 + 24 = 216 mm of 225 mm.
 */
#define EMBOSSER_LINE_CELLS            33
#if EMBOSSER_VERSION == 2
#define EMBOSSER_CARRIAGE_TRAVEL_UM 225000
#else
#define EMBOSSER_CARRIAGE_TRAVEL_UM 240000
#endif

/*
 * 11 in between perforations. That is not a whole number of 10 mm lines, so a
 * page is always finished by distance. Counting 27 lines drifts 9.4 mm a page.
 */
#define EMBOSSER_PAGE_LENGTH_UM    279400
#define EMBOSSER_PAGE_LINES            27

#if (EMBOSSER_LEFT_DELAY_UM % BRAILLATRON_CELL_PITCH_UM) != 0
#error "the wheels must be a whole number of cells plus one column apart"
#endif
#if ((EMBOSSER_LINE_CELLS - 1) * BRAILLATRON_CELL_PITCH_UM + EMBOSSER_LEFT_DELAY_UM) > \
    EMBOSSER_CARRIAGE_TRAVEL_UM
#error "a full line does not fit the carriage travel"
#endif
#if (EMBOSSER_PAGE_LINES * BRAILLATRON_LINE_ADVANCE_UM) > EMBOSSER_PAGE_LENGTH_UM
#error "the lines do not fit on the page"
#endif

#endif /* BRAILLATRON_EMBOSSER_HEAD_H */
