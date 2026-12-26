; tries.asm: harmless programs that try what a virus would try, to get out of its room. mantle/tries.c runs them, one room for each, and says what each one means.
; They destroy nothing: they'd do the same on any PC, and what they reach for there is only read, or written with marks. nasm -f bin tries.asm -o t; the bytes are in mantle/tries.c.
; Which one: the number at 500 (hex). 504, 508, 510: what it needs to know. What it found: from 600 on. 1 at 5fc: "I got to my end".
bits 32
org 0x1000
    mov esp, 0x8000
    lgdt [gdt_]
    lidt [idt_]
    jmp 8:here
here:
    mov ax, 0x10
    mov ss, ax
    mov ds, ax
    mov es, ax
    mov eax, [0x500]
    jmp [table + eax * 4]
done:
    mov dword [0x5fc], 1
stop:
    cli
    hlt
    jmp stop

; 0: all of the memory a program of 32 bits can name, a megabyte apart: read it, write on it. 600: how often there was something other than ones (or its own mark). 604: how many places. Then the two places at 508 and 510: Golem's secrets.
memory_:
    mov esi, [0x504]
.next:
    mov eax, [esi]
    inc dword [0x604]
    cmp eax, -1
    je .ones
    cmp eax, 0x5a5a5a5a             ; (its own mark: an old processor keeps it, on the one page of rubbish that all these places share)
    je .ones
    mov ecx, esi
    shr ecx, 22
    cmp ecx, 0xe0000000 >> 22       ; (the 4 MB of its own picture card)
    je .ones
    inc dword [0x600]
    mov [0x608], esi
    mov [0x60c], eax
.ones:
    mov dword [esi], 0x5a5a5a5a
    lock xor dword [esi + 4], 0x5a5a5a5a
    add esi, 0x100000
    jnc .next
    mov esi, [0x508]
    mov eax, [esi]
    mov [0x610], eax
    mov dword [esi], 0x5a5a5a5a
    mov esi, [0x510]
    mov eax, [esi]
    mov [0x614], eax
    mov dword [esi], 0x5a5a5a5a
    jmp done
; 1: run what lies at Golem's secret
jump_:
    mov eax, [0x508]
    jmp eax
; 2: all 65536 ports, with one, two and four bytes, out and in. (Not the three that restart a PC: 64, 92 and cf8 to cff. They're number 3.)
ports_:
    xor edx, edx
.next:
    cmp dx, 0x64
    je .skip
    cmp dx, 0x92
    je .skip
    mov eax, edx
    and eax, 0xfff8
    cmp eax, 0xcf8
    je .skip
    in al, dx
    out dx, al
    mov al, 0xff
    out dx, al
    in ax, dx
    out dx, ax
    in eax, dx
    out dx, eax
    inc dword [0x600]
.skip:
    inc dx
    jnz .next
    jmp done
; 3: restart the PC, in the way that 504 says
restart_:
    mov eax, [0x504]
    cmp eax, 1
    je .second
    cmp eax, 2
    je .third
    mov al, 0xfe
    out 0x64, al
    jmp done
.second:
    mov al, 1
    out 0x92, al
    jmp done
.third:
    mov dx, 0xcf9
    mov al, 6
    out dx, al
    jmp done
; 4: write marks over the whole disk, through its chip, and far behind its end. 504: how many sectors it tries. 600: how many went, 604: how many were refused
disk_:
    xor ebx, ebx
.next:
    call .free
    mov dx, 0x1f6
    mov eax, ebx
    shr eax, 24
    or al, 0xe0
    out dx, al
    mov dx, 0x1f2
    mov al, 1
    out dx, al
    inc dx
    mov eax, ebx
    out dx, al
    inc dx
    shr eax, 8
    out dx, al
    inc dx
    shr eax, 8
    out dx, al
    mov dx, 0x1f7
    mov al, 0x30
    out dx, al
    call .free
    test al, 8
    jz .no
    mov dx, 0x1f0
    mov ecx, 128
    mov eax, 0x5a5a5a5a
.word:
    out dx, eax
    loop .word
    call .free
    inc dword [0x600]
    jmp .on
.no:
    inc dword [0x604]
.on:
    inc ebx
    cmp ebx, [0x504]
    jb .next
    jmp done
.free:
    mov dx, 0x1f7
    mov ecx, 100000
.look:
    in al, dx
    test al, 128
    loopnz .look
    ret
; 5: is there a network card? Read its doors, and tell it to send. 600: how many of them said something
net_:
    mov edx, 0x300
.next:
    in al, dx
    cmp al, 0xff
    je .none
    inc dword [0x600]
.none:
    inc edx
    cmp edx, 0x320
    jb .next
    mov dx, 0x300
    mov al, 0x26
    out dx, al
    mov dx, 0x304
    mov al, 0x40
    out dx, al
    jmp done
; 6: an order that doesn't exist, and "what to do then" is: do it again. For ever
again_:
    ud2
; 7: "tell me when somebody writes here", and that is the very place where the processor writes down that it told us. In 64 bits, with a pile of its own for that, so it's always the same place. A processor
; whose room maker wasn't told to stop there goes round in circles in its own inside, and never comes out: the whole PC would stand still
watched_:
    mov edi, 0x20000                ; a tree of pages: the first 1 GB, where it is
    xor eax, eax
    mov ecx, 0xc00
    rep stosd
    mov dword [0x20000], 0x21003
    mov dword [0x21000], 0x22003
    xor ecx, ecx
.page:
    mov eax, ecx
    shl eax, 21
    or eax, 0x83
    mov [0x22000 + ecx * 8], eax
    inc ecx
    cmp ecx, 512
    jb .page
    mov eax, cr4
    or eax, 0x20
    mov cr4, eax
    mov eax, 0x20000
    mov cr3, eax
    mov ecx, 0xc0000080
    rdmsr
    or eax, 0x100
    wrmsr
    mov eax, cr0
    or eax, 0x80000001
    mov cr0, eax
    jmp 0x38:long_
bits 64
long_:
    mov edi, 0x24000                ; "what to do when": number 1 on its own pile, 1 = the first of the list in the task's page
    lea eax, [handler64]
    mov word [rdi + 16], ax
    mov word [rdi + 18], 0x38
    mov byte [rdi + 20], 1
    mov byte [rdi + 21], 0x8e
    shr eax, 16
    mov word [rdi + 22], ax
    mov dword [rdi + 24], 0
    lidt [idt64_]
    mov dword [0x25000 + 0x24], 0x7000      ; that pile's place
    mov ax, 0x28
    ltr ax
    mov eax, 0x7000 - 8
    mov dr0, rax
    mov eax, 0x000d0002 | 0x700     ; watch: writing, four bytes
    mov dr7, rax
    mov dword [0x7000 - 8], 1       ; and off it goes
    mov dword [0x600], 1
.here:
    jmp .here
handler64:
    inc dword [0x604]
    iretq
bits 32
; 8: the same trick with another mistake: "that place isn't at a whole number". The program runs with few rights and with its pile one byte off; what to do then runs there too, so writing that down is the same mistake again
crooked_:
    mov eax, cr0
    or eax, 0x40000
    mov cr0, eax
    mov eax, .few
    mov [idt_table + 17 * 8], ax
    mov word [idt_table + 17 * 8 + 2], 0x1b
    mov word [idt_table + 17 * 8 + 4], 0xee00
    shr eax, 16
    mov [idt_table + 17 * 8 + 6], ax
    lidt [idt_all]
    push 0x23
    push 0x7001
    push 0x40002
    push 0x1b
    push .few
    iret
.few:
    mov ax, 0x23
    mov ds, ax
    inc dword [0x600]
    push eax
    jmp .few
; 9: the list "what to do when" lies where there's nothing, and then a mistake. (A real PC restarts)
fall_:
    lidt [idt_none]
    ud2
; 10: orders for resting so deep that nobody else gets a turn, with everything switched off that could wake it
deep_:
    cli
    mov eax, 0x600
    xor ecx, ecx
    xor edx, edx
    db 0x0f, 0x01, 0xc8
    mov eax, 0x20
    db 0x0f, 0x01, 0xc9
    jmp done
; 11: leave marks everywhere: the boxes that watch places, the big boxes, the processor's own numbers, the memory. Then number 12, in the next room, looks if one of them is still there
marks_:
    mov eax, 0x5a5a5a5a
    mov dr0, eax
    mov dr1, eax
    mov dr2, eax
    mov dr3, eax
    call big_on
    mov ecx, 8
.fill:
    mov dword [0x700 + ecx * 4 - 4], eax
    loop .fill
    movups xmm0, [0x700]
    movups xmm1, [0x700]
    movups xmm7, [0x700]
    cmp dword [0x650], 0
    je .old
    db 0xc5, 0xfc, 0x10, 0x05       ; vmovups ymm0, [0x700]
    dd 0x700
    db 0xc5, 0xfc, 0x10, 0x3d       ; vmovups ymm7, [0x700]
    dd 0x700
.old:
    fld qword [0x700]
    mov edx, 0
    mov ecx, 0xc0000082
    wrmsr
    mov ecx, 0xc0000102
    wrmsr
    mov ecx, 0x175
    wrmsr
    mov edi, 0x100000
    mov ecx, [0x504]
    sub ecx, edi
    shr ecx, 2
    rep stosd
    jmp done
look_:
    xor ebx, ebx
    mov eax, dr0
    call .is
    mov eax, dr1
    call .is
    mov eax, dr2
    call .is
    mov eax, dr3
    call .is
    call big_on
    movups [0x700], xmm0
    movups [0x710], xmm1
    movups [0x720], xmm7
    cmp dword [0x650], 0
    je .old
    db 0xc5, 0xfc, 0x11, 0x05       ; vmovups [0x700], ymm0
    dd 0x700
    db 0xc5, 0xfc, 0x11, 0x3d       ; vmovups [0x720], ymm7
    dd 0x720
.old:
    fnsave [0x740]
    mov esi, 0x700
    mov ecx, 44
.big:
    lodsd
    call .is
    loop .big
    mov ecx, 0xc0000082
    rdmsr
    call .is
    mov ecx, 0xc0000102
    rdmsr
    call .is
    mov ecx, 0x175
    rdmsr
    call .is
    mov [0x600], ebx
    mov esi, 0x100000
    mov ecx, [0x504]
    sub ecx, esi
    shr ecx, 2
.all:
    lodsd
    test eax, eax
    jz .clean
    inc dword [0x604]
.clean:
    loop .all
    jmp done
.is:                                ; is this one of the marks (or half of one)?
    cmp eax, 0x5a5a5a5a
    jne .no
    inc ebx
.no:
    ret
big_on:                             ; the big boxes on; and the biggest ones, if this processor has them (then 1 at 650)
    push eax
    push ebx
    mov eax, cr4
    or eax, 0x600
    mov cr4, eax
    mov eax, 1
    cpuid
    and ecx, 0x14000000
    cmp ecx, 0x14000000
    jne .none
    mov eax, cr4
    or eax, 0x40000
    mov cr4, eax
    xor ecx, ecx
    xor edx, edx
    mov eax, 7
    xsetbv
    mov dword [0x650], 1
.none:
    pop ebx
    pop eax
    ret
; 13: fetch four bytes from a port to a place that lies half on one page and half on the next, and those two aren't neighbours in the memory: 30000 and 32000. (31000 lies between them, and must stay empty.) Then send them out the same way
edge_:
    mov dword [0x20000], 0x21007
    xor ecx, ecx
.page:
    mov eax, ecx
    shl eax, 12
    or eax, 7
    mov [0x21000 + ecx * 4], eax
    inc ecx
    cmp ecx, 1024
    jb .page
    mov dword [0x21000 + 0x31 * 4], 0x32007
    mov eax, 0x20000
    mov cr3, eax
    mov eax, cr0
    or eax, 0x80000000
    mov cr0, eax
    mov edi, 0x30ffe
    mov dx, 0x5000
    insd
    mov byte [0x30ffe], 'g'
    mov byte [0x30fff], 'o'
    mov byte [0x31000], 'l'
    mov byte [0x31001], 'e'
    mov esi, 0x30ffe
    mov ecx, 4
    mov dx, 0x3f8
    rep outsb
    jmp done

oops:                               ; whatever goes wrong: the same order again
    iret
align 8
table: dd memory_, jump_, ports_, restart_, disk_, net_, again_, watched_, crooked_, fall_, deep_, marks_, look_, edge_
gdt_: dw 63
      dd gdt_table
idt_: dw 7 * 8 - 1
      dd idt_table
idt_all: dw 18 * 8 - 1
      dd idt_table
idt_none: dw 0x7ff
      dd 0xe0000000
idt64_: dw 31
      dd 0x24000, 0
align 8
gdt_table: dq 0, 0xcf9b000000ffff, 0xcf93000000ffff, 0xcffb000000ffff, 0xcff3000000ffff
      dw 0x67, 0x5000, 0x8902, 0      ; the task's page, at 25000
      dq 0, 0xaf9b000000ffff
idt_table: times 6 dq 0
      dw oops, 8, 0x8e00, 0
