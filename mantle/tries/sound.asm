; sound.asm: a small program for "mantle sound test" (mantle/trials/sound.c): it finds the sound card of its PC, and plays what lies ready in its memory. It knows nothing about Mantle: on a real PC with such a card it would do the same.
; nasm -f bin sound.asm     The bytes stand in mantle/trials/sound.c (sound_program).
; 500: so many ticks it waits at the end (until the last of it was heard).   600: how far it got: 1 found, 2 plays, 3 done, 9 there's no card   604: how often its list called   608, 610: the time when it began and when it was done
bits 32
org 0x1000
    mov esp, 0x8000
    mov ebx, 0x80000000                                    ; look through the list of parts
look:
    mov eax, ebx
    call ask
    cmp eax, 0x24158086
    je found
    add ebx, 0x800
    cmp ebx, 0x80010000
    jb look
    mov dword [0x600], 9
    jmp rest
ask:                                                       ; eax: which place of the list; the answer in eax
    mov dx, 0xcf8
    out dx, eax
    mov dx, 0xcfc
    in eax, dx
    ret
found:
    mov dword [0x600], 1
    lea eax, [ebx + 4]                                     ; its doors on, and it may fetch by itself
    call ask
    mov ax, 5
    out dx, ax
    lea eax, [ebx + 16]
    call ask
    and eax, 0xfffc
    mov esi, eax                                           ; esi: the mixer
    lea eax, [ebx + 20]
    call ask
    and eax, 0xfffc
    mov edi, eax                                           ; edi: the boxes
    lea edx, [edi + 0x2c]                                  ; wake it
    mov eax, 2
    out dx, eax
    lea edx, [esi + 2]                                     ; as loud as it is
    xor eax, eax
    out dx, ax
    lea edx, [esi + 0x18]
    mov ax, 0x808
    out dx, ax
    lea edx, [edi + 0x10]                                  ; the list lies at 10000, and has 6 lines
    mov eax, 0x10000
    out dx, eax
    lea edx, [edi + 0x15]
    mov al, 5
    out dx, al
    rdtsc
    mov [0x608], eax
    mov [0x60c], edx
    lea edx, [edi + 0x1b]                                  ; go
    mov al, 1
    out dx, al
    mov dword [0x600], 2
wait_:
    mov ecx, 2000
pause_:
    pause
    loop pause_
    lea edx, [edi + 0x16]                                  ; what happened?
    in ax, dx
    test al, 8
    jz no_call
    inc dword [0x604]
    push eax
    mov ax, 8                                              ; ("I know, forget it")
    out dx, ax
    pop eax
no_call:
    test al, 1
    jz wait_
    rdtsc
    mov [0x610], eax
    mov [0x614], edx
    mov dword [0x600], 3
last:                                                      ; the last of it is still on its way to the loudspeaker
    rdtsc
    sub eax, [0x610]
    cmp eax, [0x500]
    jb last
rest:
    cli
    hlt
    jmp rest
