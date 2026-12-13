#ifndef WINDOW_POS_H
#define WINDOW_POS_H

// Saved-window-position validation. Deliberately free of <windows.h> so it
// can be unit-tested with the host compiler.

// Pixels of the window that must remain on screen, on each axis, for a
// saved position to be restored.
const int WINDOW_MIN_VISIBLE = 50;

// The desktop area, e.g. the virtual screen spanning all monitors.
struct ScreenBounds {
    int left;
    int top;
    int width;
    int height;
};

// True if a window at (x, y) of the given size would leave at least
// WINDOW_MIN_VISIBLE pixels inside the screen bounds horizontally and
// vertically, so the user can still see and drag it.
bool IsPositionRestorable(int x, int y, int width, int height, const ScreenBounds& screen);

#endif // WINDOW_POS_H
