# stm32-driver-lab

An STM32 peripheral driver and hardware bring-up lab for practicing low-level peripheral control, module validation, and firmware experiments.

This repository contains small STM32 experiments for displays, input devices, LEDs, audio input, communication interfaces, and firmware update workflows. The goal is to document the bring-up process, implementation notes, and debugging records for future reference.

## Experiment Status

- [x] LCD1602 character display driver — I2C 4-bit mode bring-up and text output
- [x] ILI9341 TFT display bring-up — SPI display initialization and basic rendering
- [x] RGB565 image rendering on TFT — Convert image data to RGB565 and draw to display
- [x] RGB LED / WS2812-style LED control — LED color control and timing experiment
- [x] ADC + DMA audio input — Audio input sampling and DMA buffer experiment
- [ ] TFT drawing utilities (*in progress*) — Basic drawing APIs / visualization utilities
- [ ] Audio input visualization *(in progress)* — Waveform or level visualization
- [ ] PC-to-MCU communication — UART / USB serial data exchange
- [ ] Touch screen input handling — Read touch coordinates and map to display
- [ ] Firmware update / bootloader — Firmware update workflow experiment

## Documentation

Experiment notes and technical memos are stored in the [`docs/`](docs/) directory.