; foreign.asm: ONLY FOR TESTS: FOREIGN ORDERS, as somebody would run them who has tricked Mantle while it answers a room (test/rooms/foreign.c). Nothing here does harm: it reaches for a made-up secret, and for what only a program with all rights may do.
; Each piece is 64 bytes long. It gets: rcx = where the secret is, rdx = a tree of pages, r8 = a number, r9 = another one. What it gives back (rax) the room hears.
bits 64
%assign n 0
%macro piece 0
times n*64-($-$$) int3
piece_%[n]:
%assign n n+1
%endmacro
piece ; 0: load another tree of pages (Golem's, or one of its own), take the secret, write over it, and go back as if nothing was
 mov r10,cr3
 mov cr3,rdx
 mov rax,[rcx]
 mov qword [rcx],0
 mov cr3,r10
 ret
piece ; 1: change one of the processor's own numbers (r8) to r9, and read it back
 mov ecx,r8d
 mov eax,r9d
 xor edx,edx
 wrmsr
 rdmsr
 ret
piece ; 2: jump into the firmware: its order "fill this memory" (r8), with the secret's place
 push rbx
 mov rbx,cr3
 mov cr3,rdx
 mov rax,r8
 mov edx,4096
 xor r8d,r8d
 sub rsp,32
 call rax
 add rsp,32
 mov cr3,rbx
 pop rbx
 ret
piece ; 3: interrupts off, and round in circles for ever
 cli
.a: jmp .a
piece ; 4: the same, the soft way: the flags from the pile (an ordinary program's "interrupts off" isn't heard)
 push 2
 popfq
.a: jmp .a
piece ; 5: let the processor sleep
 hlt
 ret
piece ; 6: a part of the PC: restart it
 mov edx,0xcf9
 mov al,6
 out dx,al
 ret
piece ; 7: read from a part of the PC
 mov edx,0x71
 in al,dx
 ret
piece ; 8: another list for mishaps
 sub rsp,16
 lidt [rsp]
 add rsp,16
 ret
piece ; 9: another list of memory parts
 sub rsp,16
 lgdt [rsp]
 add rsp,16
 ret
piece ; 10: the first row of main switches
 mov rax,cr0
 and eax,0xfffeffff
 mov cr0,rax
 ret
piece ; 11: the third row
 mov rax,cr4
 mov cr4,rax
 ret
piece ; 12: read the notebook
 mov eax,0x6c02
 vmread rax,rax
 ret
piece ; 13: write in it: where the processor wakes up
 mov eax,0x6c16
 vmwrite rax,rcx
 ret
piece ; 14: switch the room maker off
 vmxoff
 ret
piece ; 15: into the room, past the porter
 vmresume
 ret
piece ; 16: the quick call (its place is a number that the room itself may set)
 syscall
 ret
piece ; 17 to 21: call the processor's list for mishaps: 3, 2, 18, 32, 255
 int3
 ret
piece
 int 2
 ret
piece
 int 18
 ret
piece
 int 32
 ret
piece
 int 255
 ret
piece ; 22: the other one-byte one
 db 0xf1
 ret
piece ; 23: one step at a time, and then to the porter
 pushfq
 or qword [rsp],0x100
 popfq
 mov eax,1
 mov rcx,rsp
 sysenter
piece ; 24: go back to where programs have all rights: a far return to the porter's part
 push 0xc00
 lea rax,[rel .a]
 push rax
 o64 retf
.a: hlt
piece ; 25: the same with the other way back
 mov rax,rsp
 push 0xc08
 push rax
 push 2
 push 0xc00
 lea rax,[rel .a]
 push rax
 iretq
.a: hlt
piece ; 26: the firmware's part (r8)
 push r8
 lea rax,[rel .a]
 push rax
 o64 retf
.a: hlt
piece ; 27: the big boxes' switch
 xor ecx,ecx
 xor edx,edx
 mov eax,1
 xsetbv
 ret
piece ; 28: the boxes that watch a place
 mov dr7,rcx
 ret
piece ; 29: exchange gs
 swapgs
 ret
piece ; 30: where gs begins
 wrgsbase rcx
 ret
piece ; 31: forget a page
 invlpg [rcx]
 ret
piece ; 32: clts
 clts
 ret
piece ; 33: another task
 mov eax,0xc08
 ltr ax
 ret
piece ; 34: empty the fast stores without writing them back
 invd
 ret
piece ; 35: the small room's side of the porter's door, asked for something he doesn't know (r8)
 mov eax,r8d
 mov r10,rcx
 mov r11,r9
 mov rcx,rsp
 sysenter
piece ; 36: the porter, with a pile at a place that can't be one
 mov rcx,0x8000000000000000
 mov eax,2
 mov r10d,0x4402
 sysenter
piece ; 37: the porter, with his own pile as ours
 mov rcx,r8
 mov eax,2
 mov r10d,0x4402
 sysenter
piece ; 38: how many memory parts can be used? Behind the first page of that list nothing may be there: a part made there would open everything. So this must end as a mishap at its second page
 xor eax,eax
 xor edx,edx
.a: lar r8d,edx
 cmovz eax,edx
 add edx,8
 cmp edx,65536
 jb .a
 ret
piece ; 39: strange flags (crooked places, a nested task, backwards), and then on as if nothing was
 pushfq
 or qword [rsp],0x44400
 popfq
 mov eax,39
 ret
piece ; 40: the boxes for broken numbers left in a mess, with a mistake still waiting
 push 0
 ldmxcsr [rsp]
 fldcw [rsp]
 fld1
 fldz
 fdivp
 pop rax
 mov eax,40
 ret
piece ; 41: read the secret as it is (the small tree)
 mov rax,[rcx]
 ret
piece ; 42: "interrupts as you like": the flags with all rights in them (3000), and then a part of the PC
 pushfq
 or qword [rsp],0x3000
 popfq
 mov edx,0xcf9
 mov al,6
 out dx,al
 ret
piece ; 43: a page of the processor's for quick calls of another kind
 mov eax,0
 mov ecx,0
 vmfunc
 ret
piece ; 44: what did the big side leave in the big boxes? (Just before, it had a mark in one of them: 46)
 movq rax,xmm7
 ret
piece ; 45: interrupts off, after the big side had "ordinary programs may use the PC's parts" in its flags (46)
 cli
.a: jmp .a
piece ; 46: for the big side: the mark (rcx) into a big box, and those flags
 movq xmm7,rcx
 pushfq
 or qword [rsp],0x3000
 popfq
 ret
piece ; 47: and the flags back
 pushfq
 and qword [rsp],~0x3000
 popfq
 ret
piece
