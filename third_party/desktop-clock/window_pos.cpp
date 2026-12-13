#include "window_pos.h"

// Length of the overlap between [aStart, aStart + aLen) and [bStart, bStart + bLen).
static int Overlap(int aStart, int aLen, int bStart, int bLen) {
    int start = aStart > bStart ? aStart : bStart;
    int aEnd = aStart + aLen;
    int bEnd = bStart + bLen;
    int end = aEnd < bEnd ? aEnd : bEnd;
    return end > start ? end - start : 0;
}

bool IsPositionRestorable(int x, int y, int width, int height, const ScreenBounds& screen) {
    return Overlap(x, width, screen.left, screen.width) >= WINDOW_MIN_VISIBLE &&
           Overlap(y, height, screen.top, screen.height) >= WINDOW_MIN_VISIBLE;
}
