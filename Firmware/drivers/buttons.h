#ifndef __BUTTONS_H
#define __BUTTONS_H
#include <stdbool.h>

typedef enum {
    ONE,
    TWO,
    THREE,
    FOUR,
    FIVE,
    SIX,
    NONE
} buttonReturned;

void activateButtons();
buttonReturned getButton();
bool buttonHeld(buttonReturned b);





#endif /* __BUTTONS_H */