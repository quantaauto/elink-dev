#include "slcan.h"

#include <string.h>

static const uint32_t BITRATES[] = {10000, 20000, 50000, 100000, 125000, 250000, 500000, 800000, 1000000};

slcan_cmd_t slcan_parse(const char *line, uint32_t *value)
{
    const size_t len = strlen(line);
    *value = 0;
    if (len == 0) {
        return SLCAN_CMD_NONE;
    }
    if (len == 1) {
        switch (line[0]) {
        case 'O':
        case 'L':
            return SLCAN_CMD_OPEN;
        case 'C':
            return SLCAN_CMD_CLOSE;
        case 'V':
            return SLCAN_CMD_VERSION;
        case 'N':
            return SLCAN_CMD_SERIAL;
        case 'F':
            return SLCAN_CMD_FLAGS;
        case 'i':
            return SLCAN_CMD_INFO;
        case 'q':
            return SLCAN_CMD_CAR_INFO;
        default:
            return SLCAN_CMD_REFUSED;
        }
    }
    if (len == 2 && line[0] == 'S' && line[1] >= '0' && line[1] <= '8') {
        *value = BITRATES[line[1] - '0'];
        return SLCAN_CMD_BITRATE;
    }
    if (len == 2 && line[0] == 'Z' && (line[1] == '0' || line[1] == '1')) {
        *value = (uint32_t)(line[1] - '0');
        return SLCAN_CMD_STAMPS;
    }
    if (len == 2 && line[0] == 'Q' && (line[1] == '0' || line[1] == '1' || line[1] == '3' || line[1] == '7')) {
        *value = (uint32_t)(line[1] - '0');
        return SLCAN_CMD_CAR;
    }
    return SLCAN_CMD_REFUSED;
}

static char *hex(char *p, uint32_t value, int digits)
{
    for (int i = digits - 1; i >= 0; i--) {
        *p++ = "0123456789ABCDEF"[value >> (4 * i) & 0xF];
    }
    return p;
}

size_t slcan_format(const can_frame_t *f, bool stamp, char out[SLCAN_FRAME_MAX])
{
    char *p = out;
    const uint8_t len = f->len > 8 ? 8 : f->len;
    *p++ = f->rtr ? (f->ext ? 'R' : 'r') : (f->ext ? 'T' : 't');
    p = hex(p, f->id, f->ext ? 8 : 3);
    *p++ = (char)('0' + len);
    for (uint8_t i = 0; i < len && !f->rtr; i++) {
        p = hex(p, f->data[i], 2);
    }
    if (stamp) {
        p = hex(p, f->time_ms % 60000, 4); /* SLCAN: milliseconds, starts again every minute */
    }
    *p++ = SLCAN_OK;
    *p = '\0';
    return (size_t)(p - out);
}
