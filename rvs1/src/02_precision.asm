; Medium level under the explicit event-timing interpretation in REPORT_RU.md.
; OC1A/OC1B hardware deadlines are exact; queued USART start time is NOT +/-4 cycles.
.device ATmega8
.equ LEVEL = 2
.include "config.inc"
.include "firmware.inc"
