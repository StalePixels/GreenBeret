; The speaker's interrupt, in main memory.
;
; CTC channel 0 gives an interrupt every _wave_step x 16 T-states of 28 MHz. A half of a
; wave is _wave_low or _wave_high of those, and with noise the low half has a random
; length. First, _wave_wait tenths of a frame pass in silence.

SECTION code_user

PUBLIC _wave_isr
PUBLIC _wave_start
PUBLIC _wave_stop
PUBLIC _wave_count
PUBLIC _wave_low
PUBLIC _wave_high
PUBLIC _wave_wait
PUBLIC _wave_noise
PUBLIC _wave_step

defc CTC0 = 0x183B
defc RUN = 0x87                 ; interrupt, timer / 16, reset, a constant follows
defc RUN_SLOW = 0xA7            ; the same with / 256
defc TENTH = 219                ; of a frame, in 256 T-states

_wave_isr:
    push af
    push hl
    ld hl,_wave_count
    dec (hl)
    jr nz,out
    ld a,(_wave_wait)
    or a
    jr nz,begin
    ld a,(level)
    xor 0x10
    ld (level),a
    out (0xFE),a
    ld a,(_wave_high)
    jr nz,set                   ; xor left the level: high
    ld a,(_wave_noise)
    or a
    ld a,(_wave_low)
    jr z,set
    push de                     ; a 16 bit Galois register
    ld de,(random)
    srl d
    rr e
    jr nc,even
    ld a,d
    xor 0xB4
    ld d,a
even:
    ld (random),de
    ld a,e
    and 0x1F
    pop de
    inc a
set:
    ld (hl),a
out:
    pop hl
    pop af
    ei
    reti

begin:                          ; the silence is over
    xor a
    ld (_wave_wait),a
    inc a
    ld (hl),a
    call run
    jr out

run:
    push bc
    ld bc,CTC0
    ld a,RUN
    out (c),a
    ld a,(_wave_step)
    out (c),a
    pop bc
    ret

; Both are called with interrupts off, from the frame interrupt.
_wave_start:
    ld a,1
    ld (_wave_count),a
    ld a,(_wave_wait)
    or a
    jr z,run
    ld (_wave_count),a
    ld bc,CTC0
    ld a,RUN_SLOW
    out (c),a
    ld a,TENTH
    out (c),a
    ret

_wave_stop:
    ld bc,CTC0
    ld a,3
    out (c),a
    xor a
    ld (level),a
    out (0xFE),a
    ret

SECTION data_user

random: defw 0xACE1

SECTION bss_user

_wave_count: defs 1
_wave_low:   defs 1
_wave_high:  defs 1
_wave_wait:  defs 1
_wave_noise: defs 1
_wave_step:  defs 1
level:       defs 1
