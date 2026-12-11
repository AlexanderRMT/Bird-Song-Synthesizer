#ifndef __CLI_H
#define __CLI_H

// Serial command shell on the UART (115200 8N1).
// Call cliInit() once after uartInit(), then cliStep() from the main loop.
// Type "help" in a terminal for the command list.

void cliInit(void);
void cliStep(void);

#endif /* __CLI_H */
