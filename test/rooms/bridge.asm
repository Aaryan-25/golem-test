; bridge.asm: the way between the big side and the small room (mantle/walls/second.c), in the processor's own words. nasm -f bin bridge.asm gives the bytes that stand there
; (o_bridge), and nasm -DORDERS -f bin bridge.asm the two orders of the small room that look first (o_careful).
; The bridge lies in both trees of pages, at the same place: its first page is this program, the second one the numbers (NUM), the third the list for mishaps, the fourth the pile for mishaps.
bits 64
%ifndef ORDERS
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
; IN: the big side goes into the small room. It comes back here behind its own call, when the small room asks for something, or stumbled.
in_: pushfq
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 cli                            ; nothing interrupts on the way (on the small side it's allowed again: "back" brings its own flags)
 mov NUM(BIG_RSP),rsp
 lidt NUM(SMALL_LIST)           ; its own list for mishaps
 mov rax,NUM(SMALL_CR0)
 mov cr0,rax
 mov rax,NUM(SMALL_CR4)         ; (without "global": this throws away the lasting ways too)
 mov cr4,rax
 mov rsp,NUM(SMALL_RSP)
 mov rax,NUM(SMALL_CR3)
 mov cr3,rax                    ; the small tree
 jmp back
times 128-($-in_) int3
; OUT: the small room asks for something. rax = 0 when the answer is there.
out_: pushfq
 cli
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 mov rdx,rsp
 xor ecx,ecx
 mov rax,NUM(BIG_CR3)
 mov cr3,rax
 mov NUM(SMALL_RSP),rdx
big: mov NUM(WHY),rcx
 mov rax,NUM(BIG_CR4)
 mov cr4,rax
 mov rax,NUM(BIG_CR0)
 mov cr0,rax
 mov rsp,NUM(BIG_RSP)           ; (first our own pile, then our own list: the small side says where its pile is, and the firmware's list writes onto the pile it finds)
 lidt NUM(BIG_LIST)
back: xor eax,eax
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
; A MISHAP in the small room: which one, where, and for which place. Then out, and that room is over.
mishap: pop rcx
 add ecx,256
 pop r8
 pop r9
 mov r10,cr2
 mov rax,NUM(BIG_CR3)
 mov cr3,rax
 mov NUM(AT),r9
 mov NUM(PLACE),r10
 mov NUM(MORE),r8
 jmp big
times 320-($-in_) int3
; number 2 (NMI): only counted, at the beginning of the pile for mishaps, and on it goes
nmi: lock inc qword [rel in_ + 3*4096]
 iretq
times 336-($-in_) int3
; the others, 16 bytes each. Some bring a number with them, the others get a 0
%assign i 0
%rep 32
s%+i:
%if !(i==8 || (i>=10 && i<=14) || i==17 || i==21 || i==29 || i==30)
 push byte 0
%endif
 push byte i
 jmp mishap
times 336+16*(i+1)-($-in_) int3
%assign i i+1
%endrep
; THE PC WANTS SOMETHING while the small side works (numbers 32 to 255: the firmware's clock, the Wi-Fi ...). The firmware isn't in the small tree. So each such interrupt is carried to it:
; go to the big tree, onto Golem's own pile, and call the firmware's piece for that number, exactly as the processor would have done it. So its clock goes on, and with it the PC's alarm clock.
; When it's back: did the small side work longer than LIMIT allows? Then it goes round in circles, and that's a mishap like any other (number 255): out, and the room is over.
; The processor put where the small side was onto a pile that is only for this (the third one in the page for piles).
carry_: xchg rax,[rsp]          ; (each little call below leaves its own place here: that tells the number)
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
 mov rax,NUM(BIG_CR3)
 mov cr3,rax
 mov rsp,NUM(BIG_RSP)
 and rsp,-16
 mov rax,NUM(BIG_CR4)
 mov cr4,rax
 mov rax,NUM(BIG_CR0)
 mov cr0,rax
 lidt NUM(BIG_LIST)
 inc qword NUM(CALLS)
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
 mov rax,NUM(SMALL_CR0)
 mov cr0,rax
 mov rax,NUM(SMALL_CR4)
 mov cr4,rax
 mov rsp,rbp
 mov rax,NUM(SMALL_CR3)
 mov cr3,rax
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
 mov ecx,256+255
 jmp big
times 1216-($-in_) int3
calls_:
%rep 224
 call near carry_
%endrep
%else
; THE TWO ORDERS THAT LOOK FIRST. They lie in the page with the small room's orders, at 1024, and the table of lines that may be written at 2048.
; write a line of the notebook: only if the table has a 1 for it
w_: mov eax,ecx
 shr eax,1
 jc no_
 cmp eax,0x4000
 jae no_
 bt dword [rel w_ + 1024],eax
 jnc no_
 cmp ecx,0x4002
 je one_
 cmp ecx,0x4012
 je two_
 cmp ecx,0x4826
 je three_
 cmp ecx,0x6800
 je four_
 cmp ecx,0x6804
 je five_
do_: vmwrite rcx,rdx
 setbe al
 movzx eax,al
 ret
times 128-($-w_) int3
; change one of the processor's own numbers: only the room's own for quick calls, and "a part is broken: I know"
n_: lea eax,[rcx+0x3fffff7f]   ; (minus c0000081)
 cmp eax,3
 jbe yes_
 lea eax,[rcx+0x3ffffefe]   ; (minus c0000102)
 cmp eax,1
 jbe yes_
 cmp ecx,0x17a
 jne no_
yes_: mov rax,rdx
 shr rdx,32
 wrmsr
 ret
no_: ud2
; three lines of the notebook of which only a part may be changed. What the rest must be, Golem's side wrote behind these orders (at 512 and 520).
; 4002, what stops the room: only "tell me when it can listen" (4) and "after one step" (8000000). Never whether the wall stands, or whether ports are watched.
one_: mov eax,edx
 xor eax,[rel w_ + 512]
 and eax,0xf7fffffb
 jnz no_
 jmp do_
; 4012, how to go in: only "64 bits or not" (512)
two_: mov eax,edx
 xor eax,[rel w_ + 520]
 and eax,0xfffffdff
 jnz no_
 jmp do_
; 4826, whether the room rests: only 0 and 1. (With 3 it would wait for another processor to call, for ever)
three_: cmp rdx,1
 ja no_
 jmp do_
; 6800, its first main switches: never "do without the fast store" (60000000): the processor would leave that on for us
four_: test edx,0x60000000
 jnz no_
 jmp do_
; 6804, its other main switches: those that Golem keeps (which ones: at 528) must be as they are (at 536)
five_: mov rax,rdx
 and rax,[rel w_ + 528]
 cmp rax,[rel w_ + 536]
 jne no_
 jmp do_
%endif
