; void ring_copy(uint8_t *to, const uint8_t *from) __z88dk_callee
;
; 8 rows of 8 pixels, from a picture to a raster of 256 pixels a row. In C:
;
;   for (r = 8; r; --r, to += 256, from += 8)
;       memcpy(to, from, 8);

SECTION code_user

PUBLIC _ring_copy

_ring_copy:
    pop hl
    pop de                      ; to
    ex (sp),hl                  ; from
    ld a,8
row:
    push de
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    pop de
    inc d
    dec a
    jr nz,row
    ret
