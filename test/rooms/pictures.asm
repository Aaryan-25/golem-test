; pictures.asm: a harmless little disk that draws patterns in one picture mode, for test/rooms/pictures.sh. nasm -DMODE=0x13 ... The room's own processor draws, as an old game would.
org 0x7c00
bits 16
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    sti
%if MODE >= 0x100
    mov ax, 0x4f01                  ; what is the mode like?
    mov cx, MODE
    mov di, 0x8000
    int 0x10
    cmp ax, 0x4f
    jne bad
    mov ax, 0x4f02
    mov bx, MODE | 0x4000
    int 0x10
    cmp ax, 0x4f
    jne bad
    cli                             ; 32 bits, to reach e0000000
    lgdt [list]
    mov eax, cr0
    or al, 1
    mov cr0, eax
    jmp 8:far32
bits 32
far32:
    mov ax, 16
    mov ds, ax
    mov es, ax
    mov edi, [0x8028]
    xor edx, edx                    ; y
.y: xor ecx, ecx                    ; x
.x:
%if MODE = 0x112 || MODE = 0x115 || MODE = 0x118
    mov eax, ecx                    ; red grows with x, green with y, blue in stripes
    shr eax, 2
    shl eax, 8
    mov al, dl
    shl eax, 8
    test cl, 32
    jz .n
    mov al, 0xff
.n: mov [edi], eax
    add edi, 4
%elif MODE = 0x111 || MODE = 0x114 || MODE = 0x117
    mov eax, ecx
    shr eax, 5
    shl eax, 11
    test dl, 16
    jz .n
    or eax, 0x7e0
.n: mov [edi], ax
    add edi, 2
%else
    mov eax, ecx
    xor eax, edx
    mov [edi], al
    inc edi
%endif
    inc ecx
    cmp cx, [0x8012]
    jb .x
    inc edx
    cmp dx, [0x8014]
    jb .y
    jmp $
bits 16
list: dw 23
    dd list0
    align 8
list0: dq 0, 0x00cf9b000000ffff, 0x00cf93000000ffff
bad: hlt
    jmp bad
%else
    mov ax, MODE & 0xff
    int 0x10
%if MODE = 0x04                       ; and a tone: 440 times a second, on the old loudspeaker
    mov al, 0xb6
    out 0x43, al
    mov ax, 2712
    out 0x42, al
    mov al, ah
    out 0x42, al
    in al, 0x61
    or al, 3
    out 0x61, al
%endif
%if MODE = 0x13
    mov ax, 0xa000
    mov es, ax
    xor di, di
    xor dx, dx
y1: xor cx, cx                      ; above: all 256 colours as fields; below: x exclusive-or y
x1: mov ax, cx
    cmp dx, 128
    jae low1
    shr ax, 4
    mov bx, dx
    shr bx, 3
    shl bx, 4
    and ax, 15
    or ax, bx
    cmp cx, 256
    jb put1
    mov al, 15
    jmp put1
low1: xor ax, dx
put1: stosb
    inc cx
    cmp cx, 320
    jb x1
    inc dx
    cmp dx, 200
    jb y1
%elif MODE = 0x12 || MODE = 0x0d
%if MODE = 0x12
W equ 80
H equ 480
%else
W equ 40
H equ 200
%endif
    mov ax, 0xa000
    mov es, ax
    mov dx, 0x3c4                   ; 16 stripes, through the four layers one after the other
    xor si, si
lay: mov ax, 0x0102
    mov cx, si
    shl ah, cl
    out dx, ax
    xor di, di
    mov bx, H
r2: xor bp, bp
c2: mov ax, bp
    mov cx, si
    and al, 15
    shr al, cl
    and al, 1
    neg al
    stosb
    inc bp
    cmp bp, W
    jb c2
    dec bx
    jnz r2
    inc si
    cmp si, 4
    jb lay
    mov ax, 0x0f02
    out dx, ax
    mov dx, 0x3ce                   ; write way 2 with a mask of dots: a white line from corner to corner; it needs reading before each write
    mov ax, 0x0205
    out dx, ax
    xor cx, cx
d3: mov bx, cx
    mov ax, cx
    push dx
    mov dx, W
    mul dx
    pop dx
    mov si, cx
    shr si, 3
    add si, ax
    and bl, 7
    mov ax, 0x8008
    push cx
    mov cl, bl
    shr ah, cl
    pop cx
    out dx, ax
    mov al, 15
    xchg al, [es:si]
    inc cx
    cmp cx, 190
    jb d3
    mov ax, 0xff08                  ; write way 1: copy a field of the card's memory with rep movsb
    out dx, ax
    mov ax, 0x0105
    out dx, ax
    push es
    pop ds
    mov si, 8
    mov di, W * 100 + 20
    mov dx, 60
cp: mov cx, 16
    rep movsb
    add si, W - 16
    add di, W - 16
    dec dx
    jnz cp
    mov dx, 0x3ce                   ; write way 0 with exclusive-or, fixed colour: a field that turns the colours round
    mov ax, 0x0005
    out dx, ax
    mov ax, 0x0f00
    out dx, ax
    mov ax, 0x0f01
    out dx, ax
    mov ax, 0x1803
    out dx, ax
    mov di, W * 170 + 4
    mov dx, 20
xr: mov cx, 30
xs: or byte [di], 1
    inc di
    loop xs
    add di, W - 30
    dec dx
    jnz xr
%elif MODE = 0x04
    mov ax, 0xb800
    mov es, ax
    xor di, di
    mov ax, 0x1be4
    mov cx, 4096
    rep stosw
    mov ax, 0xaaaa
    mov di, 80 * 40
    mov cx, 40 * 20
    rep stosw
    mov ah, 0x0c                    ; and dots through the BIOS: a line
    mov al, 3
    mov cx, 200
b4: mov dx, cx
    dec dx
    int 0x10
    loop b4
%elif MODE = 0x06
    mov ax, 0xb800
    mov es, ax
    xor di, di
    mov ax, 0xf00f
    mov cx, 4096
    rep stosw
%elif MODE = 0x99                   ; mode X: 13h, and then the layers taken apart, 320 by 240
    mov ax, 0x13
    int 0x10
    mov dx, 0x3c4
    mov ax, 0x0604
    out dx, ax
    mov dx, 0x3d4
    mov si, regs
    mov cx, 10
rx: lodsw
    out dx, ax
    loop rx
    mov dx, 0x3c2
    mov al, 0xe3
    out dx, al
    mov ax, 0xa000
    mov es, ax
    xor si, si
px: mov dx, 0x3c4
    mov ax, 0x0102
    mov cx, si
    shl ah, cl
    out dx, ax
    xor di, di
    xor bx, bx
yx: mov bp, si
xx: mov ax, bp
    add ax, bx
    shr ax, 1
    stosb
    add bp, 4
    cmp bp, 320
    jb xx
    inc bx
    cmp bx, 240
    jb yx
    inc si
    cmp si, 4
    jb px
    mov dx, 0x3c8                   ; a paint box of our own: from black to orange
    xor al, al
    out dx, al
    inc dx
    xor cx, cx
pal: mov al, cl
    shr al, 2
    out dx, al
    mov al, cl
    shr al, 3
    out dx, al
    mov al, 0
    out dx, al
    inc cx
    cmp cx, 256
    jb pal
%endif
%if MODE < 0x99 && MODE != 0x12     ; words, by the BIOS
    xor ax, ax
    mov ds, ax
    mov ah, 2
    mov bh, 0
    mov dx, 0x0302
    int 0x10
    mov si, words
wo: lodsb
    or al, al
    jz we
    mov ah, 0x0e
    mov bx, 0x000e
    int 0x10
    jmp wo
words: db "Hello, room {42}!", 13, 10, "gjpqy ABCXYZ", 0
we:
%endif
    mov ah, 0                       ; a key: back to letters
    int 0x16
    mov ax, 3
    int 0x10
    mov ax, 0x0e4b
    int 0x10
    hlt
    jmp $
regs: dw 0x0d06, 0x3e07, 0x4109, 0xea10, 0xac11, 0xdf12, 0x0014, 0xe715, 0x0616, 0xe317
%endif
    times 510 - ($ - $$) db 0
    dw 0xaa55
    times 65536 - 512 db 0
