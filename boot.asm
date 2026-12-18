[org 0x7C00]
[bits 16]

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov [boot_drive], dl

    ; Print 'B' to confirm Stage 1 MBR is alive
    mov ah, 0x0E
    mov al, 'B'
    int 0x10

    ; Load Stage 2 (4 sectors from LBA 1) to 0x0000:0x7E00 using LBA
    mov si, dap_stage2
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; Jump to Stage 2 with boot_drive in DL
    mov dl, [boot_drive]
    jmp 0x0000:0x7E00

disk_error:
    mov ah, 0x0E
    mov al, 'E'
    int 0x10
.hang:
    hlt
    jmp .hang

boot_drive db 0

align 4
dap_stage2:
    db 0x10         ; Size of DAP (16 bytes)
    db 0x00         ; Reserved
    dw 4            ; Number of sectors to read (2 KB)
    dw 0x7E00       ; Offset
    dw 0x0000       ; Segment
    dq 1            ; Starting LBA (sector 1)

times 510-($-$$) db 0
dw 0xAA55
