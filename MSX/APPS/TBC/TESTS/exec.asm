        org 0100h

        if CHECKARGS
        ld a,(0080h)
        or a
        jr nz,bad
        ld a,(005Ch)
        or a
        jr nz,bad
        endif
        ld a,MARKER
        ld (09000h),a
        jp 0
bad:    ld a,0EEh
        ld (09000h),a
        jp 0

        end
