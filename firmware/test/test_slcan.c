/* cc -Wall -Wextra -I firmware/test/stub -I firmware/main firmware/test/test_slcan.c firmware/main/slcan.c -o t && ./t */
#include "slcan.h"

#include <stdio.h>
#include <string.h>

static int s_failed;

static void frame(const char *want, can_frame_t f, bool stamp)
{
    char out[SLCAN_FRAME_MAX];
    const size_t n = slcan_format(&f, stamp, out);
    if (strcmp(out, want) != 0 || n != strlen(want)) {
        printf("FAIL frame: got %s, want %s\n", out, want);
        s_failed++;
    }
}

static void command(const char *line, slcan_cmd_t want, uint32_t want_value)
{
    uint32_t value;
    const slcan_cmd_t got = slcan_parse(line, &value);
    if (got != want || value != want_value) {
        printf("FAIL command '%s': got %d %lu\n", line, got, (unsigned long)value);
        s_failed++;
    }
}

int main(void)
{
    frame("t1232AB01\r", (can_frame_t){.id = 0x123, .len = 2, .data = {0xAB, 0x01}}, false);
    frame("t7FF0\r", (can_frame_t){.id = 0x7FF}, false);
    frame("T18DAF11080011223344556677\r",
          (can_frame_t){.id = 0x18DAF110, .ext = true, .len = 8,
                        .data = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77}}, false);
    frame("r1004\r", (can_frame_t){.id = 0x100, .rtr = true, .len = 4}, false);
    frame("R000001000\r", (can_frame_t){.id = 0x100, .rtr = true, .ext = true}, false);
    frame("t0011FFEA5F\r", (can_frame_t){.id = 1, .len = 1, .data = {0xFF}, .time_ms = 59999}, true);
    frame("t0011FF0000\r", (can_frame_t){.id = 1, .len = 1, .data = {0xFF}, .time_ms = 60000}, true);
    /* the longest line fits its buffer */
    frame("T1FFFFFFF8FFFFFFFFFFFFFFFFEA5F\r",
          (can_frame_t){.id = 0x1FFFFFFF, .ext = true, .len = 8, .time_ms = 59999,
                        .data = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}}, true);

    command("", SLCAN_CMD_NONE, 0);
    command("O", SLCAN_CMD_OPEN, 0);
    command("L", SLCAN_CMD_OPEN, 0);
    command("C", SLCAN_CMD_CLOSE, 0);
    command("S6", SLCAN_CMD_BITRATE, 500000);
    command("S8", SLCAN_CMD_BITRATE, 1000000);
    command("S9", SLCAN_CMD_REFUSED, 0);
    command("Q0", SLCAN_CMD_CAR, 0);
    command("Q1", SLCAN_CMD_CAR, 1);
    command("Q3", SLCAN_CMD_CAR, 3);
    command("Q7", SLCAN_CMD_CAR, 7);
    command("Q5", SLCAN_CMD_REFUSED, 0);
    command("q", SLCAN_CMD_CAR_INFO, 0);
    command("Z1", SLCAN_CMD_STAMPS, 1);
    command("i", SLCAN_CMD_INFO, 0);
    /* nothing that asks for a transmission is ever taken */
    const char *sends[] = {"t1232AB01", "T18DAF1100", "r1000", "R000001000", "t", "T", "r", "R", "O1", "x"};
    for (size_t i = 0; i < sizeof(sends) / sizeof(sends[0]); i++) {
        command(sends[i], SLCAN_CMD_REFUSED, 0);
    }
    printf(s_failed ? "%d FAILED\n" : "slcan: all passed\n", s_failed);
    return s_failed != 0;
}
