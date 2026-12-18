[bits 32]

global vmm_load_cr3
vmm_load_cr3:
    mov eax, [esp + 4]
    mov cr3, eax
    ret

global vmm_enable_paging
vmm_enable_paging:
    mov eax, [esp + 4]
    mov cr3, eax
    mov eax, cr0
    or eax, 0x80000000
    mov cr0, eax
    ret

global vmm_flush_tlb
vmm_flush_tlb:
    mov eax, [esp + 4]
    invlpg [eax]
    ret
