#ifndef __BUTTONS_H
#define __BUTTONS_H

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





#endif /* __BUTTONS_H */