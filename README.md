# Bio-Acoustic Bird Song Synthesizer

This is our EE186 final project. It's Kevin Capcha and Alexander Magdaleno. We're building it on a Nucleo-L4R5ZI-P.

The board generates bird calls from scratch with Direct Digital Synthesis (DDS). It doesn't play audio files. Milestone 1 ports the Cornell ECE 4760 birdsong synthesizer to the STM32.

Each milestone says what the board should do when we're done with it. Then it lists where to find what we need. We pick the order ourselves. The demo is Thursday, Dec 11, from 12:15 to 3:15 PM.

## Parts

- Nucleo-L4R5ZI-P
- PAM8302A mono 2.5 W class D amp
- 3 W 4 Ω enclosed speaker
- MAX4466 electret mic amp with adjustable gain
- 2.42" 128x64 OLED module (SSD1309, 7-pin, SPI mode)
- Two 100 kΩ pots
- Push buttons

## Who does what

Kevin handles the code that moves data in and out of the chip. Alex does all the hardware. Alex also writes the synth math and the OLED driver.

| Alex | Kevin |
| --- | --- |
| All the wiring: amp, speaker, pots, buttons, OLED, mic | TIM6 and the DAC output (DMA later if we need it) |
| DDS engine: phase accumulator, envelopes, swoop and chirp curves | Button interrupts with debounce |
| M2 engine: FM, harmonics, new species | Play/sequence state machine |
| M3 pitch extraction: mic samples to tuples | USART command shell |
| SSD1309 OLED driver over SPI, plus the status screen | All ADC work: pots, and mic sampling with DMA |
| | Interrupt priorities |

### Where our code connects

We agree on these three things before either of us writes code that depends on them.

- Kevin's timer ISR asks Alex's engine for the next sample.
- Kevin's ADC fills buffers. Alex's pitch code reads them.
- Kevin's CLI and pot readings write the parameter struct. Alex's engine reads it.

## How the code is organized

`main.c` only ties things together. It calls each module's init function. Then it runs the main loop. Every driver gets its own `.h` and `.c` file.

We also keep drivers and application code apart.

- A driver owns its peripheral's registers. It sets the peripheral up. It defines that peripheral's interrupt handler. It exposes a small API in its header. Nothing else touches those registers.
- Application code never touches registers. That covers the synth, sequencer, pitch code, CLI and UI. It's plain C, so we can test it on a laptop before the hardware works.
- Shared types go in one header that we both include. That's the parameter struct, the tuple type and the sample callback.

```
src/
  main.c            init calls and the main loop
  shared/
    params.h        parameter struct, tuple type, interface signatures
  drivers/
    audio_out.c/.h  TIM6 and DAC                     (Kevin)
    adc_in.c/.h     pots and mic, ADC with DMA       (Kevin)
    uart.c/.h       USART                            (Kevin)
    buttons.c/.h    EXTI and debounce                (Kevin)
    spi.c/.h        SPI peripheral                   (Alex)
    ssd1309.c/.h    OLED commands, framebuffer       (Alex)
  app/
    synth.c/.h      DDS, envelopes, curves, M2 engine (Alex)
    sequencer.c/.h  play/sequence state machine      (Kevin)
    pitch.c/.h      pitch extraction to tuples       (Alex)
    cli.c/.h        command parsing                  (Kevin)
    ui.c/.h         status screen                    (Alex)
```

Some rules we follow:

- Interrupt handlers live in the driver that owns the peripheral. Their names match the startup file's vector table exactly. A typo means the default handler runs instead, and the board hangs.
- Anything shared between an ISR and the main loop is `volatile`. State private to a file is `static`.
- Every header has include guards. It only exposes what other files need.
- Each file has one owner. We tell each other before editing the other person's files.

## Getting started

Kevin can start right away on a bare Nucleo. He doesn't need any of Alex's wiring.

First we agree on the three interfaces. Then Kevin writes stand-ins for Alex's side. For example, a "next sample" function that returns a fixed sine wave. That way his code runs before the real engine exists.

Here's what Kevin can build and test now:

- TIM6 at the sample rate, toggling a GPIO. He checks the rate on a scope.
- DAC output, probed directly on the scope. He doesn't need the amp or speaker for this.
- Button interrupts with debounce, using the Nucleo's onboard button.
- The play/sequence state machine, calling the stand-in play functions.
- The USART shell over the ST-LINK USB connection.
- ADC with DMA. A jumper from the DAC pin to an ADC pin gives him a known test signal.
- The interrupt priority plan.

Three things wait on Alex. Real sound needs the amp and speaker. Real knob and mic input needs the pots and mic. Real swoops and chirps need the engine.

## Milestone 1: core synthesizer

**When we're done:** the board plays a Northern Cardinal call through the speaker. It builds the sound from scratch with DDS.

- A hardware timer sets the audio rate somewhere between 40 and 44.1 kHz. Audio goes out the onboard DAC to the amp and speaker.
- Pressing a button plays one sound once. The sound is a swoop, a chirp or silence. It lasts about 130 ms no matter how long the button is held.
- Every sound fades in and fades out with a linear envelope. There are no clicks or pops.
- Sequence mode chains sounds into a full cardinal call.
- Interrupts handle all the timing. There are no delay loops.

**Who:** Alex wires the DAC, amp, speaker and buttons. Alex writes the DDS engine, envelopes and curves. Kevin sets up TIM6 and the DAC. Kevin also writes the button interrupts and the play/sequence state machine.

**Where to look:**

- Course: Lab 2. Lectures 4, 5 and 7.
- ST: the RM0432 chapters on clocks, timers, the DAC, NVIC and EXTI. DS12023 and UM2179 for pins. AN3126 and AN4776.
- Cornell: all four versions of the birdsong lab. The Birdsong synthesis page. The DDS, keypad and sound synthesis pages. The demo repo's `Audio` and `Human_Input` folders have the RP2040 versions.
- Parts: the PAM8302 guide.
- Textbooks: Zhu Ch. 11, 12, 14, 15 and 21. Ch. 21 ends with a music synthesizer that uses amplitude envelopes. Yiu Ch. 7 and 13. Valvano Ch. 6, 9 and 10.

## Milestone 2: multi-species synthesis

**When we're done:** we can change the sound live, and the board can do birds besides the cardinal.

- The two knobs change start and end frequency, sweep curvature, chirp duration and tempo while sound plays. Serial commands can change them too.
- We can adjust modulation depth and harmonic layers.
- There's at least one new species or custom call next to the cardinal.
- The OLED shows the current mode, the active preset and the parameter values.

**Who:** Alex wires the pots and OLED. Alex turns the engine into the M2 version and adds the new species. Alex also writes the OLED driver and status screen. Kevin reads the pots on the ADC and writes the USART shell. Both feed the parameter struct. The pots are 100 kΩ, so their ADC channels need a long sampling time or the readings come out low and noisy. DS12023's ADC table lists the max source resistance for each sampling time.

**Where to look:**

- Course: Lectures 3, 6 and 7.
- ST: the RM0432 chapters on the ADC, USART and SPI. AN2834. UM2179 for the virtual COM port.
- Cornell: the keypad lab spec. Its 5730 extension fits a second song. The Birdsong synthesis page shows how to fit curves. The sound synthesis page covers FM. The current lab page mentions additive synthesis.
- Recordings: Macaulay Library and All About Birds.
- Parts: the SSD1309 datasheet and our OLED module's listing.
- Textbooks: Zhu Ch. 20 and 22. Valvano Ch. 8 and 11. Yiu Ch. 18 covers sending printf to a UART.

## Milestone 3: live input and resynthesis

**When we're done:** the board hears a bird call and sings it back. It never records the call.

- The mic picks up a live call through the ADC. A call played from a phone works.
- The board tracks the call's pitch in real time.
- It keeps only short (frequency, amplitude, duration) tuples. It throws away the raw audio.
- The M2 engine plays the tuples back through the DAC.

**Who:** Alex wires the mic. Alex writes the pitch code that turns samples into tuples, and his engine plays them. Kevin sets up the timer-triggered ADC sampling with DMA that fills the buffers.

**Where to look:**

- Course: Lecture 7. It covers sampling, Nyquist, aliasing and ADC modes.
- ST: the RM0432 chapters on the ADC, DMA and DMAMUX. AN2834.
- Pitch detection: Hunter Adams's FFT page. The CMSIS-DSP real FFT docs. The YIN paper. The demo repo's `Audio/f_Audio_FFT` folder has an FFT pipeline for the RP2040.
- Parts: the MAX4466 guide and datasheet.
- Textbooks: Zhu Ch. 19 and 20 cover ADC with DMA and ping-pong buffers. Zhu Ch. 24 covers M4 DSP instructions but not the FFT. Yiu Ch. 21 and 22 cover the CMSIS-DSP library. Valvano Ch. 10 and 11.

## Final demo, Dec 11

**When we're done:** the project does everything the proposal promised. Both of us can explain any part of it.

- Everything in the proposal runs on one board.
- The project covers at least three of the five graded categories.
- We have a poster. Our code is submitted.

**Who:** both of us. Each of us should be able to explain the other's half.

**Where to look:**

- Course: the Final Project Guidelines and our proposal.
- Evidence for the poster: the report checklist on Cornell's serial lab spec suggests scope traces and spectrograms. [Merlin](https://merlin.allaboutbirds.org) tells us if our bird passes as real.

## References

### EE186 course files

| Source | What it's for |
| --- | --- |
| Lecture 3, Memory Mapped IO | `volatile`, GPIO registers, bus layout |
| Lecture 4, Interrupts | NVIC, priorities, EXTI |
| Lecture 5, Timers | Clock tree, PSC/ARR, preemption, SysTick |
| Lecture 6, Serial Buses | UART, SPI, I2C |
| Lecture 7, Analog Signals, ADC, DAC | Sampling, aliasing, ADC modes, DAC registers and triggers |
| Lab 2, Sorry to Interrupt | EXTI and timer interrupts at the register level. Also lists RM0432 sections. |
| HW2 | Q3 covers `volatile`. Q5 covers ISR ordering. |
| Final Project Guidelines | Grading categories, demo rules |
| Our proposal | Milestones, parameters, tuple format, parts list |

### STMicroelectronics

| Source | What it's for |
| --- | --- |
| RM0432, STM32L4+ reference manual | §6 RCC, §8 GPIO, §9 SYSCFG, §11 DMA, §12 DMAMUX, §15 NVIC, §16 EXTI, §21 ADC, §22 DAC, §40 TIM6/TIM7, §50 USART, §52 SPI, §57 Debug ([chapter list](https://docs.dirba.io/rm0432-stm32l4+/)) |
| [DS12023, STM32L4R5 datasheet](https://www.st.com/resource/en/datasheet/stm32l4r5zi.pdf) | Pin definitions, alternate functions |
| [UM2179, Nucleo-144 user manual](https://www.st.com/resource/en/user_manual/dm00368330-stm32-nucleo144-boards-mb1312-stmicroelectronics.pdf) | Header pinout, LEDs, buttons, virtual COM port |
| [ES0393, errata](https://www.st.com/resource/en/errata_sheet/es0393-stm32l4rxxx-and-stm32l4sxxx-device-errata-stmicroelectronics.pdf) | Known silicon bugs |
| [AN3126, DAC audio](https://www.st.com/resource/en/application_note/an3126-audio-and-waveform-generation-using-the-dac-in-stm32-products-stmicroelectronics.pdf) | DAC triggers, DMA, sine generation, buffered output |
| [AN4776, timer cookbook](https://www.st.com/resource/en/application_note/an4776-generalpurpose-timer-cookbook-for-stm32-microcontrollers-stmelectronics.pdf) | Timer time base and triggers |
| [AN2834, ADC accuracy](https://www.st.com/resource/en/application_note/cd00211314-getting-started-with-adc-values-conversion-stmicroelectronics.pdf) | Sampling time, noise, averaging |
| PM0214, Cortex-M4 programming manual | FPU and DSP instructions. Search st.com for PM0214. |

### Cornell ECE 4760 (Hunter Adams, Bruce Land)

| Source | What it's for |
| --- | --- |
| [Current birdsong lab](https://vanhunteradams.com/Pico/Birds/Birdsong.html) | Reading list, key concepts, the Merlin goal, weekly checkpoints |
| [Birdsong synthesis](https://vanhunteradams.com/Pico/Birds/Birdsong_synthesis.html) | Breaking the song into pieces, swoop and chirp fits, envelopes, putting the song together |
| [Serial lab spec](https://vanhunteradams.com/Pico/Birds/Birdsong_serial.html) | Fitted constants in the text, 130 ms timing, report checklist |
| [Keypad lab spec](https://vanhunteradams.com/Pico/Birds/Birdsong_keypad.html) | Program structure, envelope length, the 4-piece extension |
| [2025 lab version](https://vanhunteradams.com/Pico/Birds/Birdsong_2025.html) | Week-by-week checkpoints |
| [DDS page](https://people.ece.cornell.edu/land/courses/ece4760/PIC32/DDS/DDS.html) | How DDS works |
| [Keypad page](https://vanhunteradams.com/Pico/Keypad/Keypad.html) | Debounce state machine |
| [Sound synthesis page](http://people.ece.cornell.edu/land/courses/ece4760/PIC32/index_sound_synth.html) | Envelopes, FM synthesis |
| [FFT page](https://vanhunteradams.com/FFT/FFT.html) | FFT derivation and C code |
| [RP2040 demo repo](https://github.com/vha3/Hunter-Adams-RP2040-Demos) | `Audio/a_Timer_Interrupt_DDS_Demo`, `Audio/c_Audio_Beep_Synthesis_Single_Core`, `Audio/f_Audio_FFT`, `Human_Input/Keypad` |

### Parts, DSP and textbooks

| Source | What it's for |
| --- | --- |
| [SSD1309 datasheet](https://www.crystalfontz.com/controllers/SolomonSystech/SSD1309) | OLED commands and init |
| [PAM8302 guide](https://learn.adafruit.com/adafruit-pam8302-mono-2-5w-class-d-audio-amplifier) | Amp wiring |
| [MAX4466 guide](https://learn.adafruit.com/adafruit-microphone-amplifier-breakout) | Mic wiring and gain |
| [CMSIS-DSP real FFT](https://arm-software.github.io/CMSIS-DSP/latest/group__RealFFTF32.html) | The `arm_rfft_fast_f32` API |
| [YIN paper](https://cagnazzo.wp.imt.fr/files/2013/05/2002_JASA_YIN.pdf) | Pitch tracking in the time domain |
| Zhu, *Embedded Systems with ARM Cortex-M Microcontrollers in Assembly Language and C*, 3rd ed. | Ch. 11 Interrupts. Ch. 12 Fixed point, floating point and the FPU. Ch. 14 GPIO. Ch. 15 Timers. Ch. 19 DMA. Ch. 20 ADC. Ch. 21 DAC. Ch. 22 Serial. Ch. 24 DSP instructions. Written for the STM32L4. |
| Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed. | Ch. 7 and 8 Interrupts. Ch. 13 Floating point. Ch. 14 Debug and trace. Ch. 18 I/O retargeting. Ch. 21 M4 DSP. Ch. 22 CMSIS-DSP. Covers the core, not STM32 peripherals. |
| Valvano, *Embedded Systems: Introduction to ARM Cortex-M Microcontrollers*, Vol. 1, 4th ed. | Ch. 6 State machines. Ch. 7 Fixed and floating point. Ch. 8 UART and SSI. Ch. 9 Interrupts and profiling. Ch. 10 Analog I/O and music generation. Ch. 11 FIFOs and serial with interrupts. Written for TI's TM4C, so we use it for concepts. |
| [Macaulay Library 130905](https://macaulaylibrary.org/asset/130905) | The cardinal recording Cornell used |