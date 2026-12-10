#ifndef __PARAMS_H
#define __PARAMS_H
#include <stdint.h>

#define frequencyUpdate 44016

typedef uint16_t (*callbackFunction)(void);
typedef enum {
    CHIRP1,
    CHIRP2,
    SWOOP1,
    SWOOP2,
    SWOOP3,
    SILENCE
} soundProduced;

#endif /* __PARAMS_H */
