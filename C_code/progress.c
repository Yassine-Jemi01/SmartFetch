#include <stdio.h>
#include <string.h>
#include "sysinfo.h"

void make_progress_bar(
    char *out,
    size_t size,
    double percentage,
    int width
) {
    if (!out || size == 0) {
        return;
    }

    if (percentage < 0.0) {
        percentage = 0.0;
    }

    if (percentage > 100.0) {
        percentage = 100.0;
    }

    if (width < 0) {
        width = 0;
    }

    int filled =
        (int)((percentage / 100.0) * width);

    size_t pos = 0;

    if (pos + 1 < size) {
        out[pos++] = '[';
    }

    for (
        int i = 0;
        i < width && pos + 1 < size;
        i++
    ) {
        const char *block =
            i < filled ? "█" : "░";

        size_t block_len =
            strlen(block);

        if (pos + block_len >= size) {
            break;
        }

        memcpy(
            out + pos,
            block,
            block_len
        );

        pos += block_len;
    }

    if (pos + 1 < size) {
        out[pos++] = ']';
    }

    if (pos < size) {
        snprintf(
            out + pos,
            size - pos,
            " %.0f%%",
            percentage
        );
    }

    out[size - 1] = '\0';
}
