; A column of pixels, with a place that is open where the picture has 227. In C:
;
;   void column_put(void)
;   {
;       const uint8_t *p = put_from;
;       uint8_t *q = put_to, n = put_rows;
;       do {
;           if (*p != 227)
;               *q = *p;
;           ++q;
;           p += put_step;
;       } while (--n);
;   }
;
; Keeps IX and IY. Changes AF, BC, DE and HL.

SECTION code_user

PUBLIC _column_put
PUBLIC _put_from, _put_to, _put_step, _put_rows

_column_put:
    ld a,(_put_step)
    ld (column_step+2),a
    ld a,(_put_rows)
    ld b,a
    ld hl,(_put_from)
    ld de,(_put_to)
    ld c,227
column_next:
    ld a,(hl)
    cp c
    jr z,column_open
    ld (de),a
column_open:
    inc de
column_step:
    add hl,0x0000
    djnz column_next
    ret

_put_from:  defs 2
_put_to:    defs 2
_put_step:  defs 1
_put_rows:  defs 1
