#ifndef __UI_H
#define __UI_H

#include <stdint.h>

#define UI_REFRESH_MS 50

// Redraws the whole status screen. Call from the main loop only, never from an interrupt.
void uiDraw(void);

#endif /* __UI_H */
