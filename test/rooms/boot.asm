; (Each 32 KB are loaded to 10000 hex, and the BIOS moves them up, to 200000 and on, where there's room for everything.)
; boot.asm: starts fake.c on the pretend PC: loads it from the disk and switches the processor to 64 bits. For test/rooms/run.sh.
org 0x7c00
bits 16
 cli
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,0x7c00
 mov [drv],dl
 mov cx,SECS/64+1
 mov si,dap
.r: push cx
 mov ah,0x42
 mov dl,[drv]
 int 0x13
 jc $
 mov ah,0x87
 mov cx,0x4000
 push si
 mov si,mv
 int 0x15
 pop si
 jc $
 pop cx
 add dword [mv+26],0x8000
 add dword [dap+8],64
 loop .r
 in al,0x92
 or al,2
 out 0x92,al
 lgdt [gd]
 mov eax,cr0
 or al,1
 mov cr0,eax
 jmp 8:pm
bits 32
pm: mov ax,16
 mov ds,ax
 mov es,ax
 mov ss,ax
 cld
 xor eax,eax
 mov edi,0x100000
 mov ecx,0x100000/4
 rep stosd
 mov edi,0x200000+SECS*512
 mov ecx,(0x300000-SECS*512)/4
 rep stosd
 mov dword [0x100000],0x101003
 mov dword [0x101000],0x102003
 mov dword [0x101008],0x103003
 mov dword [0x101010],0x104003
 mov dword [0x101018],0x105003
 mov edi,0x102000
 mov eax,0x83
 mov ecx,2048
.p: mov [edi],eax
 add eax,0x200000
 add edi,8
 loop .p
 mov eax,cr4
 or eax,0x620
 mov cr4,eax
 mov eax,0x100000
 mov cr3,eax
 mov ecx,0xc0000080
 rdmsr
 or eax,0x100
 wrmsr
 mov eax,cr0
 or eax,0x80000000
 and eax,0xfffffffb
 mov cr0,eax
 jmp 24:lm
bits 64
lm: mov rsp,0x1f0000
 mov rax,ENTRY
 call rax
 jmp $
align 8
gdt: dq 0,0x00cf9a000000ffff,0x00cf92000000ffff,0x00af9a000000ffff
gd: dw 31
 dd gdt
drv: db 0
mv: times 16 db 0
 dw 0xffff
 dd 0x93010000
 db 0,0
 dw 0xffff
 dd 0x93200000
 db 0,0
 times 16 db 0
dap: db 16,0
 dw 64,0,0x1000
 dq 1
times 510-($-$$) db 0
dw 0xaa55
