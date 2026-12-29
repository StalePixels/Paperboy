; The rows of the window, by DMA, from WIN_FROM (0x2000) to WIN_TO (0x0000).
;
; run_ready sends what stays the same: both ways count up, continuous, stop at
; the end. For each row run_copy sends the two addresses and the length, once or
; twice. The CPU stands still during a copy. In C, with memcpy for the DMA:
;
;   for (; run_rows; --run_rows, ++run_from_y, ++run_to_y) {
;       to = run_to_y << 8 | run_to_x;
;       memcpy(to, 0x2000 + (run_from_y << 8 | run_from_x), run_first);
;       if (run_second)
;           memcpy(to + run_first, 0x2000 + (run_from_y << 8), run_second);
;   }

SECTION BANK_17

PUBLIC _run_ready
PUBLIC _run_copy
PUBLIC _run_from_x, _run_from_y, _run_to_x, _run_to_y, _run_rows, _run_first, _run_second

defc DMA = 0x6B

_run_ready:
    ld hl,ready_list
    ld bc,0x0E00 + DMA
    otir
    ret

ready_list:
    defb 0xC3                   ; reset
    defb 0x65, 0x00, 0x01       ; from A to B, 256 bytes
    defb 0x54, 0x02             ; A is memory and counts up, 2 cycles
    defb 0x50, 0x02             ; so is B
    defb 0xAD, 0x00, 0x00       ; continuous, B from 0x0000
    defb 0x82                   ; stop at the end
    defb 0x83, 0x83

_run_copy:
    push ix
    ld a,(_run_from_y)
    add a,0x20
    ld h,a                      ; hl = from
    ld a,(_run_to_y)
    ld d,a                      ; d = high byte of to
    ld a,(_run_rows)
    ld ixl,a
    ld c,DMA
row:
    ld a,(_run_from_x)
    ld l,a
    ld a,(_run_to_x)
    ld e,a
    ld a,(_run_first)
    ld b,a
    call run
    ld a,(_run_second)
    or a
    jr z,next
    ld b,a
    ld a,(_run_first)
    add a,e
    ld e,a
    ld l,0
    call run
next:
    inc h
    inc d
    dec ixl
    jr nz,row
    pop ix
    ret

run:                            ; b bytes from hl to de
    ld a,0x7D
    out (c),a
    out (c),l
    out (c),h
    out (c),b
    xor a
    out (c),a
    ld a,0xAD
    out (c),a
    out (c),e
    out (c),d
    ld a,0xCF                   ; load
    out (c),a
    ld a,0x87                   ; go
    out (c),a
    nop
    nop
    ret

SECTION BANK_17

_run_from_x:  defb 0
_run_from_y:  defb 0
_run_to_x:    defb 0
_run_to_y:    defb 0
_run_rows:    defb 0
_run_first:   defb 0
_run_second:  defb 0
