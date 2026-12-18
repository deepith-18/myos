[org 0x7E00]
[bits 16]

stage2_start:
    mov [s2_boot_drive], dl

    mov ah, 0x0E
    mov al, '2'
    int 0x10

    ; Enable Fast A20 gate
    in al, 0x92
    or al, 2
    out 0x92, al

    ; Detect physical memory using BIOS INT 15h, EAX=0xE820
    ; Store entry count at 0x5000 (uint32_t) and entries at 0x5004 (24 bytes each)
    xor ebx, ebx
    mov dword [0x5000], 0
    mov di, 0x5004
.e820_loop:
    mov eax, 0xE820
    mov edx, 0x534D4150     ; 'SMAP'
    mov ecx, 24
    mov dword [di + 20], 1  ; ACPI 3.0 Extended Attributes default
    int 0x15
    jc .e820_done
    cmp eax, 0x534D4150
    jne .e820_done
    inc dword [0x5000]
    add di, 24
    cmp dword [0x5000], 64
    jae .e820_done
    test ebx, ebx
    jnz .e820_loop
.e820_done:

    ; Load kernel chunk 1: 64 sectors (32 KB) from LBA 5 -> 0x1000:0x0000 (0x10000)
    mov si, dap_kernel1
    mov ah, 0x42
    mov dl, [s2_boot_drive]
    int 0x13
    jc s2_disk_error

    ; Load kernel chunk 2: 64 sectors (32 KB) from LBA 69 -> 0x1800:0x0000 (0x18000)
    mov si, dap_kernel2
    mov ah, 0x42
    mov dl, [s2_boot_drive]
    int 0x13
    jc s2_disk_error

    ; Switch to 32-bit Protected Mode
    cli
    lgdt [gdt_descriptor]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp 0x08:protected_mode

s2_disk_error:
    mov ah, 0x0E
    mov al, 'K'
    int 0x10
.hang:
    hlt
    jmp .hang

s2_boot_drive db 0

align 4
dap_kernel1:
    db 0x10
    db 0x00
    dw 64           ; 64 sectors = 32 KB
    dw 0x0000
    dw 0x1000       ; 0x10000
    dq 5            ; Starting LBA 5 (after MBR + 4-sector Stage 2)

align 4
dap_kernel2:
    db 0x10
    db 0x00
    dw 64           ; 64 sectors = 32 KB
    dw 0x0000
    dw 0x1800       ; 0x18000
    dq 69           ; LBA 5 + 64

gdt_start:
    dq 0
gdt_code:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10011010b
    db 11001111b
    db 0x00
gdt_data:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b
    db 11001111b
    db 0x00
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

[bits 32]
protected_mode:
    mov ax, 0x10
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov esp, 0x90000
    jmp 0x10000

times 2048-($-$$) db 0
