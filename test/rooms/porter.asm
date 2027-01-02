; porter.asm: THE PORTER of half B of the second wall (mantle/walls/porter.c), in the processor's own words. nasm -f bin porter.asm gives the bytes that stand there (o_porter),
; and nasm -DSTUBS -f bin porter.asm the small room's side of his door (o_asks). test/rooms/bridge.py puts both there, and compares.
; He is the only one in the small tree who has the processor's rights (ring 0). Mantle answers without them, as an ordinary program (ring 3). The porter does a few fixed things and nothing else.
; HIS RULES: he never follows a place that the small room names: every place he reads or writes stands in his own numbers, or is fixed. Interrupts are off while he works. What he doesn't know, he refuses, and then the room is over.
; The pages: 0 this program, 1 his numbers and his own pile, 2 the list for mishaps, 3 three piles for mishaps, 4 the small room's side of the door, 5 the box of the hatch, 6 the sheet (512 lines of the notebook), 7 its crosses. Only 4 to 7 can be reached by the small room.
bits 64
%define SHEET 6*4096
%define CROSSES 7*4096        ; 64 bytes: this line stands on the sheet; 64 bytes: and it was changed; from 128 on: five numbers for the boxes that watch a place
; what the small room can ask the porter for (in eax)
%define F_GO 1
%define F_READ 2
%define F_OUT 3
%define F_INSIDE 4
%define F_SET 5
%define F_FORGET 6
%define F_GET_DEBUG 7
%define F_PUT_DEBUG 8
; a line of the notebook -> its place on the sheet: two bits for how wide it is, two for its kind, five for its number
%define SLOT(l) ((((l)>>13&3)<<7)|(((l)>>10&3)<<5)|((l)>>1&31))
%ifndef STUBS
%define NUM(x) [rel in_ + 4096 + x]
%define BIG_CR3 0
%define BIG_CR0 8
%define BIG_CR4 16
%define BIG_RSP 24
%define SMALL_CR3 32
%define SMALL_CR0 40
%define SMALL_CR4 48
%define SMALL_RSP 56
%define BIG_LIST 64
%define SMALL_LIST 80
%define WHY 96
%define AT 104
%define PLACE 112
%define MORE 120
%define LIMIT 128
%define CALLS 136
%define SMALL_RIP 144
%define BACK 152
%define BOXES 160
%define KINDS 168
%define PARTS 176
%define FRESH 192
%define READS 200
%define GUESS 208
%define BIG_CS 216
%define BIG_SS 220
%define BIG_DS 224
%define BIG_ES 228
%define BIG_FS 232
%define BIG_GS 236
%define BIG_FS_AT 240
%define BIG_GS_AT 248
%define FIX_STOPS 256
%define FIX_ENTER 264
%define FIX_CR4 272
%define FIX_CR4_IS 280
%define MAY_LINES 320
%define PAGES 384
%define NAME 512
%define FX 1024
%define CLEAN 1856
%define CS0 0xc00
%define SS0 0xc08
; the list of "where do I return to" is filled with places that lead nowhere: whoever ran before can't have left wrong guesses in it
%macro nowhere 0
 mov ecx,16
%%r: call %%a
%%t: pause
 lfence
 jmp %%t
%%a: call %%b
%%u: pause
 lfence
 jmp %%u
%%b: dec ecx
 jnz %%r
 add rsp,256
%endmacro
; IN: the big side lets the small room go on. It comes back behind its own call, when the small room asks at the hatch, or stumbled.
in_: pushfq
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 cli
 mov NUM(BIG_RSP),rsp
 mov eax,cs
 mov NUM(BIG_CS),eax
 mov eax,ss
 mov NUM(BIG_SS),eax
 mov eax,ds
 mov NUM(BIG_DS),eax
 mov eax,es
 mov NUM(BIG_ES),eax
 mov eax,fs
 mov NUM(BIG_FS),eax
 mov eax,gs
 mov NUM(BIG_GS),eax
 lgdt NUM(PARTS)                ; the list of memory parts with our own four lines behind the firmware's. (When a room stops, the processor always says "this list is as long as can be". So behind it lie 15 pages that aren't in the small tree, or the small room could make parts of its own there: second_start, mantle/walls/second.c)
 lidt NUM(SMALL_LIST)
 push CS0
 lea rax,[rel .c]
 push rax
 o64 retf
; (not one of the big side's flags: an ordinary program that came in with "you may use the PC's parts" in them, could)
.c: push 2
 popfq
 call small_
 lea rsp,[rel in_ + 2*4096]
; the sheet is empty: the big side may have changed the notebook
 xor eax,eax
 lea rdi,[rel in_ + CROSSES]
 mov ecx,16
 cld
 rep stosq
 call clean_                    ; (the firmware works with them too)
 call wipe_
 mov rcx,NUM(SMALL_RSP)
 mov rdx,NUM(SMALL_RIP)
 verw NUM(BIG_DS)               ; what Golem used last isn't in the processor's scratch places any more
 sti                            ; (that counts only behind the next order)
 o64 sysexit
; the big boxes, all empty, as after switching on: what one side left in them is nothing for the other. (CLEAN: a page's piece that says "all of them are empty")
clean_: xor edx,edx
 mov eax,NUM(KINDS)
 test eax,eax
 jz .f
 xrstor64 NUM(CLEAN)
 jmp .g
.f: fxrstor64 NUM(CLEAN)
.g: fninit
 ret
; nobody's numbers stay in the processor's boxes
wipe_: xor ebx,ebx
 xor ebp,ebp
 xor esi,esi
 xor edi,edi
 xor r8d,r8d
 xor r9d,r9d
 xor r10d,r10d
 xor r11d,r11d
 xor r12d,r12d
 xor r13d,r13d
 xor r14d,r14d
 xor r15d,r15d
 ret
; small_: the switches and the tree of the small room. (Called on a pile of the big side's: it isn't in the small tree, so the way back is kept in a box.)
small_: pop rdx
 mov eax,SS0
 mov ss,eax
 xor eax,eax
 mov ds,eax
 mov es,eax
 mov fs,eax
 mov gs,eax
 mov rax,NUM(SMALL_CR0)
 mov cr0,rax
 lea rsp,[rel in_ + 2*4096]
 mov rax,NUM(SMALL_CR3)
 mov cr3,rax
 mov rax,NUM(SMALL_CR4)         ; (without "global": this throws away the lasting ways too. And last: "nothing of an ordinary program's is run here" may only count in the small tree, the firmware's may say of all its pages that they're an ordinary program's)
 mov cr4,rax
 jmp rdx
; large_: the switches, the tree and the parts of the big side, and its list for mishaps. The pile: behind the big side's own. The way back is in rdx.
large_: mov rax,NUM(BIG_CR4)
 mov cr4,rax
 mov rax,NUM(BIG_CR3)
 mov cr3,rax
 mov rax,NUM(BIG_CR0)
 mov cr0,rax
 mov rsp,NUM(BIG_RSP)
 and rsp,-16
 mov eax,NUM(BIG_SS)
 mov ss,eax
 mov eax,NUM(BIG_DS)
 mov ds,eax
 mov eax,NUM(BIG_ES)
 mov es,eax
 mov eax,NUM(BIG_FS)
 mov fs,eax
 mov eax,NUM(BIG_GS)
 mov gs,eax
 mov r8,rdx
 mov eax,NUM(BIG_FS_AT)
 mov edx,NUM(BIG_FS_AT+4)
 mov ecx,0xc0000100
 wrmsr
 mov eax,NUM(BIG_GS_AT)
 mov edx,NUM(BIG_GS_AT+4)
 mov ecx,0xc0000101
 wrmsr
 cmp dword NUM(GUESS),0         ; forget all guesses that the small room (or the room) could have taught the processor
 je .n
 mov ecx,0x49
 mov eax,1
 xor edx,edx
 wrmsr
.n: nowhere
 call clean_
 lidt NUM(BIG_LIST)
 jmp r8
; A MISHAP (ring 3's or his own): which one, where, and for which place. Then out, and that room is over.
mishap: pop rcx
 add ecx,256
 pop r8
 pop r9
 mov r10,cr2
 mov NUM(AT),r9
 mov NUM(PLACE),r10
 mov NUM(MORE),r8
 jmp big
; REFUSED: the small room asked him for something that it may not (which, and for what: the numbers 104 and 112)
refuse: mov eax,eax
 mov NUM(AT),rax
 mov NUM(PLACE),r10
 mov ecx,256+257
; BIG: to the big side. rcx = why: 0 = a question at the hatch
big: cli
 cld
 mov NUM(WHY),rcx
 lea rdx,[rel .b]
 jmp large_
.b: mov rsp,NUM(BIG_RSP)
 mov eax,NUM(BIG_CS)
 push rax
 lea rax,[rel .c]
 push rax
 o64 retf
.c: call wipe_
 xor ecx,ecx
 xor edx,edx
 xor eax,eax
 pop r15
 pop r14
 pop r13
 pop r12
 pop rdi
 pop rsi
 pop rbp
 pop rbx
 popfq
 ret

; HIS DOOR (sysenter leads here: the processor itself switches to this place and to his own pile, with interrupts off). eax = what, r10 and r11 = two numbers, rcx = the small room's pile.
door: push 2                    ; (the small room's flags: none of them stays)
 popfq
 cmp eax,F_READ
 je read_
 cmp eax,F_GO
 je go_
 cmp eax,F_OUT
 je out_
 cmp eax,F_INSIDE
 je inside_
 cmp eax,F_SET
 je set_
 cmp eax,F_FORGET
 je forget_
 cmp eax,F_GET_DEBUG
 je get_debug_
 cmp eax,F_PUT_DEBUG
 je put_debug_
 jmp refuse
; back into the small room, always to the same place. rax = the answer, rcx = its pile
leave_: mov rdx,NUM(BACK)
 sti
 o64 sysexit
; read a line of the notebook: any, but not those of Golem's
read_: test r10,~0x6c3e
 jnz refuse
 mov edx,r10d
 and edx,0xc00
 cmp edx,0xc00
 je refuse
 xor eax,eax
 vmread rax,r10
 jmp leave_
; the hatch: its question lies in the box
out_: mov NUM(SMALL_RSP),rcx
 mov rax,NUM(BACK)
 mov NUM(SMALL_RIP),rax
 call lines_
 xor ecx,ecx
 jmp big
; is ecx one of the room's own numbers for quick calls? "equal" = yes
fast_: cmp ecx,0xc0000081
 jb .no
 cmp ecx,0xc0000084
 jbe .yes
 cmp ecx,0xc0000102
 je .yes
 cmp ecx,0xc0000103
.no: ret
.yes: cmp eax,eax
 ret
; read one of the processor's own numbers: what it can do (480 to 493), the version of its little program, what it says of broken parts, and the room's own for quick calls
inside_: mov r9,rcx
 mov ecx,r10d
 call fast_
 je .ok
 cmp ecx,0x8b
 je .ok
 cmp ecx,0x179
 je .ok
 cmp ecx,0x480
 jb .low
 cmp ecx,0x493
 jbe .ok
 jmp refuse
.low: cmp ecx,0x401
 jb refuse
 mov edx,ecx
 and edx,3
 cmp edx,1
 jne refuse
.ok: rdmsr
 shl rdx,32
 or rax,rdx
 mov rcx,r9
 jmp leave_
; change one: the room's own for quick calls, and "a part is broken: I know" (17a: 0)
set_: mov r9,rcx
 mov ecx,r10d
 call fast_
 je .ok
 cmp ecx,0x17a
 jne refuse
 test r11,r11
 jnz refuse
.ok: mov rax,r11
 mov rdx,r11
 shr rdx,32
 wrmsr
 mov rcx,r9
 jmp leave_
; the processor forgets what it remembers of the room's own trees of pages
forget_: mov eax,2
 invvpid rax,NUM(NAME)
 jmp leave_
; the boxes that watch a place: into the crosses' page, or out of it
get_debug_: lea r8,[rel in_ + CROSSES + 128]
 mov rax,dr0
 mov [r8],rax
 mov rax,dr1
 mov [r8+8],rax
 mov rax,dr2
 mov [r8+16],rax
 mov rax,dr3
 mov [r8+24],rax
 mov rax,dr6
 mov [r8+32],rax
 jmp leave_
put_debug_: lea r8,[rel in_ + CROSSES + 128]
 mov rax,[r8]
 mov dr0,rax
 mov rax,[r8+8]
 mov dr1,rax
 mov rax,[r8+16]
 mov dr2,rax
 mov rax,[r8+24]
 mov dr3,rax
 mov eax,[r8+32]
 mov dr6,rax
 jmp leave_
; lines_: what the small room changed on the sheet goes into the notebook. First, for 64 lines at a time: is each of them one that it may change? Then each value is taken out once, looked at if only a part of it is free, and written.
lines_: lea rsi,[rel in_ + CROSSES + 64]
 lea rdi,[rel in_ + 4096 + MAY_LINES]
 lea r8,[rel in_ + SHEET]
 xor ebx,ebx
.row: mov r9,[rsi+rbx*8]
 test r9,r9
 jz .next
 mov qword [rsi+rbx*8],0
 mov rax,[rdi+rbx*8]
 not rax
 test rax,r9
 jnz .no
.one: bsf rax,r9
 btr r9,rax
 mov ecx,ebx
 shl ecx,6
 or ecx,eax
 mov rdx,[r8+rcx*8]
 mov eax,ecx                    ; its number in the handbook
 mov r10d,ecx
 and r10d,31
 add r10d,r10d
 and ecx,0x60
 shl ecx,5
 or r10d,ecx
 and eax,0x180
 shl eax,6
 or r10d,eax
; 4002, what stops the room: only "tell me when it can listen" (4) and "after one step" (8000000)
 cmp r10d,0x4002
 jne .a
 mov eax,edx
 xor eax,NUM(FIX_STOPS)
 and eax,0xf7fffffb
 jnz .no
; 4012, how to go in: only "64 bits or not" (512)
.a: cmp r10d,0x4012
 jne .b
 mov eax,edx
 xor eax,NUM(FIX_ENTER)
 and eax,0xfffffdff
 jnz .no
; 4826, whether the room rests: only 0 and 1
.b: cmp r10d,0x4826
 jne .c
 cmp rdx,1
 ja .no
; 6800, its first main switches: never "do without the fast store" (60000000)
.c: cmp r10d,0x6800
 jne .d
 test edx,0x60000000
 jnz .no
; 6804, its other main switches: those that Golem keeps must be as they are
.d: cmp r10d,0x6804
 jne .e
 mov rax,rdx
 and rax,NUM(FIX_CR4)
 cmp rax,NUM(FIX_CR4_IS)
 jne .no
.e: vmwrite r10,rdx
 test r9,r9
 jnz .one
.next: inc ebx
 cmp ebx,8
 jb .row
 ret
.no: mov eax,100
 jmp refuse

; GO: into the room, until it stops. (test/rooms/go.asm is the same without a porter.) r11 = did it run before?
go_: push rcx
 push r11
 call lines_
 mov rsi,NUM(BOXES)
 mov edi,[rsi+136]              ; which kinds of big boxes the room has on. The processor stumbles over nonsense here, so he looks first
 test edi,edi
 jz .k
 mov eax,NUM(KINDS)
 not eax
 test eax,edi
 jnz .bad
 test edi,1
 jz .bad
 mov eax,edi
 and eax,6
 cmp eax,4
 je .bad
.k: pop r10
 push rdi
; (the first fast store, on a processor that can't empty it by itself at the way in: mantle/keeping/fresh.c)
 cmp dword NUM(READS),0
 je .f0
 cmp dword NUM(READS),2
 je .all
 lea rbx,[rel in_ + 4096 + PAGES]
 xor ecx,ecx
.p: mov rdx,[rbx+rcx*8]         ; each page once, so that the processor knows where they lie
 mov al,[rdx]
 inc ecx
 cmp ecx,16
 jb .p
 lfence
 xor ecx,ecx
.q: mov rdx,[rbx+rcx*8]
 xor eax,eax
.r: mov r8,[rdx+rax]
 add eax,64
 cmp eax,4096
 jb .r
 inc ecx
 cmp ecx,16
 jb .q
 lfence
 jmp .f0
.all: wbinvd
.f0: xor edx,edx
 mov eax,NUM(KINDS)
 test eax,eax
 jz .f
 xrstor64 [rsi+0x400]
 test edi,edi
 jz .g
 mov eax,edi
 xor ecx,ecx
 xsetbv
 jmp .g
.f: fxrstor64 [rsi+0x400]
.g: mov rax,[rsi+128]
 mov cr2,rax
 mov rcx,rsi
 cmp dword NUM(FRESH),0
 je .n
 verw NUM(BIG_DS)
.n: test r10,r10
 mov rax,[rcx]
 mov rdx,[rcx+16]
 mov rbx,[rcx+24]
 mov rbp,[rcx+40]
 mov rsi,[rcx+48]
 mov rdi,[rcx+56]
 mov r8,[rcx+64]
 mov r9,[rcx+72]
 mov r10,[rcx+80]
 mov r11,[rcx+88]
 mov r12,[rcx+96]
 mov r13,[rcx+104]
 mov r14,[rcx+112]
 mov r15,[rcx+120]
 mov rcx,[rcx+8]
 jnz .again
 vmlaunch
 jmp .no
.again: vmresume
.no: mov ebx,1                  ; the processor refused
 jmp stopped
.bad: mov eax,101
 jmp refuse
; the room stopped: the processor comes back here, on his own pile
wake: push rax
 mov rax,NUM(BOXES)
 mov [rax+8],rcx
 pop rcx
 mov [rax],rcx
 mov [rax+16],rdx
 mov [rax+24],rbx
 mov [rax+40],rbp
 mov [rax+48],rsi
 mov [rax+56],rdi
 mov [rax+64],r8
 mov [rax+72],r9
 mov [rax+80],r10
 mov [rax+88],r11
 mov [rax+96],r12
 mov [rax+104],r13
 mov [rax+112],r14
 mov [rax+120],r15
 mov rcx,cr2
 mov [rax+128],rcx
 xor ebx,ebx
 cmp dword NUM(FRESH),0
 je stopped
 nowhere
stopped: pop rdi
 mov rsi,NUM(BOXES)
 xor edx,edx
 mov eax,NUM(KINDS)
 test eax,eax
 jz .f
 test edi,edi
 jz .s
 xor ecx,ecx
 xsetbv
.s: xsave64 [rsi+0x400]
 jmp .g
.f: fxsave64 [rsi+0x400]
.g: call clean_
; the sheet: wiped, and the seven lines that every answer needs are put there at once
%assign on0 0
%assign on1 0
%assign on2 0
%assign on3 0
%assign on4 0
%assign on5 0
%assign on6 0
%assign on7 0
%macro first 1
 mov ecx,%1
 vmread [rel in_ + SHEET + SLOT(%1)*8],rcx
%assign q SLOT(%1)/64
%assign on%[q] on%[q] | (1 << (SLOT(%1) & 63))
%endmacro
 first 0x4402
 first 0x6400
 first 0x4408
 first 0x440c
 first 0x4824
 first 0x681e
 first 0x6820
 lea rdi,[rel in_ + CROSSES]
%assign i 0
%rep 8
 mov rax,on%[i]
 mov [rdi+i*8],rax
 mov qword [rdi+64+i*8],0
%assign i i+1
%endrep
; (was it a loud call, an NMI? Then the processor keeps the next ones back until somebody comes home from a call (iretq). If that were the firmware, it would fall over them. So it's done here, where they are only counted)
 cmp word [rel in_ + SHEET + SLOT(0x4402)*8],0
 jne .home
 mov rax,rsp
 push SS0
 push rax
 push 2
 push CS0
 lea rax,[rel .home]
 push rax
 iretq
.home: mov eax,ebx
 pop rcx
 call wipe_
 jmp leave_

; number 2 (NMI): only counted, at the beginning of the piles for mishaps, and on it goes
nmi: lock inc qword [rel in_ + 3*4096]
 iretq
; THE PC WANTS SOMETHING while the small room works (numbers 32 to 255). As in bridge.asm: carry it to the firmware, look at the time, and come back. The small room can't switch this off.
carry_: xchg rax,[rsp]
 push rcx
 push rdx
 push rbx
 push rbp
 push rsi
 push rdi
 push r8
 push r9
 push r10
 push r11
 push r12
 push r13
 push r14
 push r15
 cld
 lea rcx,[rel calls_]
 sub rax,rcx
 xor edx,edx
 mov ecx,5
 div ecx
 lea ebx,[rax+31]               ; the number
 mov rbp,rsp
 xor edx,edx
 mov eax,NUM(KINDS)
 test eax,eax
 jz .f
 xsave64 NUM(FX)
 jmp .x
.f: fxsave64 NUM(FX)
.x: lea rdx,[rel .l]
 jmp large_
.l: inc qword NUM(CALLS)
 shl ebx,4                      ; its line in the firmware's list
 movzx eax,word NUM(BIG_LIST)
 lea ecx,[rbx+15]
 cmp ecx,eax
 ja .none
 mov r12,NUM(BIG_LIST+2)
 add r12,rbx
 mov eax,[r12+4]
 test ah,0x80
 jz .none
 movzx ecx,word [r12]
 and eax,0xffff0000
 or eax,ecx
 mov ecx,[r12+8]
 shl rcx,32
 or rax,rcx
 mov r13,rsp
 mov edx,ss
 push rdx
 push r13
 pushfq
 or qword [rsp],0x200
 mov edx,cs
 push rdx
 lea rcx,[rel .done]
 push rcx
 jmp rax
.done: cli
.none: rdtsc
 shl rdx,32
 or rax,rdx
 cmp rax,NUM(LIMIT)
 ja .late
 lidt NUM(SMALL_LIST)
 lea rdx,[rel .s]
 push rdx
 jmp small_
.s: xor edx,edx
 mov eax,NUM(KINDS)
 test eax,eax
 jz .g
 xrstor64 NUM(FX)
 jmp .y
.g: fxrstor64 NUM(FX)
.y: mov rsp,rbp
 verw NUM(BIG_DS)
 pop r15
 pop r14
 pop r13
 pop r12
 pop r11
 pop r10
 pop r9
 pop r8
 pop rdi
 pop rsi
 pop rbp
 pop rbx
 pop rdx
 pop rcx
 pop rax
 iretq
.late: mov rax,[rbp+15*8]
 mov NUM(AT),rax
 xor eax,eax
 mov NUM(PLACE),rax
 lidt NUM(SMALL_LIST)
 mov ecx,256+255
 jmp big
align 16,int3
; the mishaps, 16 bytes each. Some bring a number with them, the others get a 0
mishaps:
%assign i 0
%rep 32
s%+i:
%if !(i==8 || (i>=10 && i<=14) || i==17 || i==21 || i==29 || i==30)
 push byte 0
%endif
 push byte i
 jmp mishap
times 16*(i+1)-($-mishaps) int3
%assign i i+1
%endrep
calls_:
%rep 224
 call near carry_
%endrep
; where the ways begin: for bridge.py, which looks whether mantle/walls/porter.c has the same numbers
 dd door-in_, wake-in_, nmi-in_, mishaps-in_, carry_-in_, calls_-in_
%else
; THE SMALL ROOM'S SIDE: the same orders at the same distances as in mantle/chips/orders.c, so nobody in Mantle has to know on which side he is. What needs the processor's rights asks the porter.
%macro at_ 1
times %1-($-s_) int3
%endmacro
s_: push rbx                    ; 0: what are you? (cpuid)
 mov r9,r8
 mov eax,ecx
 mov ecx,edx
 cpuid
 mov [r9],eax
 mov [r9+4],ebx
 mov [r9+8],ecx
 mov [r9+12],edx
 pop rbx
 ret
 at_ 32                         ; how many ticks since the start
 rdtsc
 shl rdx,32
 or rax,rdx
 ret
 at_ 48                         ; read one of the processor's own numbers
 mov r10,rcx
 mov eax,F_INSIDE
 jmp short trip
 at_ 64                         ; change one
 mov r10,rcx
 mov r11,rdx
 mov eax,F_SET
 jmp short trip
; trip: to the porter and back. He always comes back to the place behind it
trip: mov rcx,rsp
 sysenter
back_: ret
 at_ 224                        ; read a line of the notebook
 jmp read_
 at_ 240                        ; write one
 jmp write_
 at_ 448                        ; the processor forgets the room's own trees
 mov eax,F_FORGET
 jmp trip
 at_ 464                        ; the boxes that watch a place: out
 push rcx
 mov eax,F_GET_DEBUG
 call trip
 pop rcx
 lea rdx,[rel s_ - 4*4096 + CROSSES + 128]
 jmp five
 at_ 512                        ; and in
 mov rdx,rcx
 lea rcx,[rel s_ - 4*4096 + CROSSES + 128]
 call five
 mov eax,F_PUT_DEBUG
 jmp trip
 at_ 560                        ; into the room
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 mov r11,rdx
 mov eax,F_GO
 call trip
all_back: pop r15
 pop r14
 pop r13
 pop r12
 pop rdi
 pop rsi
 pop rbp
 pop rbx
 ret
; five: five numbers from rdx to rcx
five: xor eax,eax
.a: mov r8,[rdx+rax*8]
 mov [rcx+rax*8],r8
 inc eax
 cmp eax,5
 jb .a
 ret
; slot: where line ecx stands on the sheet: eax
%macro slot 0
 mov eax,ecx
 shr eax,1
 and eax,31
 mov r8d,ecx
 shr r8d,5
 and r8d,0x60
 or eax,r8d
 mov r8d,ecx
 shr r8d,6
 and r8d,0x180
 or eax,r8d
%endmacro
read_: slot
 lea r9,[rel s_ - 4*4096 + CROSSES]
 bt [r9],eax
 jnc .ask
 test ecx,~0x6c3e
 jnz .ask
 lea r9,[rel s_ - 4*4096 + SHEET]
 mov rax,[r9+rax*8]
 ret
.ask: push rax
 mov r10d,ecx
 mov eax,F_READ
 call trip
 pop rcx
 lea r9,[rel s_ - 4*4096 + SHEET]
 mov [r9+rcx*8],rax
 lea r9,[rel s_ - 4*4096 + CROSSES]
 bts [r9],ecx
 ret
; write_: onto the sheet. The porter brings it into the notebook before the room goes on, or the hatch opens. (A line for 16 or 32 bits keeps only those, as in the notebook.)
write_: test ecx,~0x6c3e
 jnz .no
 slot
 mov r8d,eax
 shr r8d,7
 jnz .a
 movzx edx,dx
.a: cmp r8d,2
 jne .b
 mov edx,edx
.b: lea r9,[rel s_ - 4*4096 + SHEET]
 mov [r9+rax*8],rdx
 lea r9,[rel s_ - 4*4096 + CROSSES]
 bts [r9],eax
 bts [r9+64],eax
 xor eax,eax
 ret
.no: mov r10d,ecx
 mov eax,99
 jmp trip
 at_ 1008                       ; the hatch
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 mov eax,F_OUT
 call trip
 jmp all_back
 dd back_-s_
%endif
