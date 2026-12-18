#include "vmm.h"
#include "pmm.h"
#include "serial.h"

extern void vmm_load_cr3(unsigned int pd_phys);
extern void vmm_enable_paging(unsigned int pd_phys);
extern void vmm_flush_tlb(unsigned int virt);

static unsigned int *kernel_pd = 0;

static void zero_page(unsigned int *page) {
    for (int i = 0; i < 1024; i++) {
        page[i] = 0;
    }
}

void vmm_map_page(unsigned int *pd, unsigned int virt, unsigned int phys, unsigned int flags) {
    unsigned int pd_idx = (virt >> 22) & 0x3FF;
    unsigned int pt_idx = (virt >> 12) & 0x3FF;

    unsigned int *pt;
    if (!(pd[pd_idx] & PAGE_PRESENT)) {
        unsigned int pt_phys = pmm_alloc_frame();
        if (!pt_phys) return;
        pt = (unsigned int *)pt_phys;
        zero_page(pt);
        pd[pd_idx] = (pt_phys & 0xFFFFF000U) | PAGE_PRESENT | PAGE_WRITE | (flags & PAGE_USER);
    } else {
        pt = (unsigned int *)(pd[pd_idx] & 0xFFFFF000U);
    }

    pt[pt_idx] = (phys & 0xFFFFF000U) | (flags & 0xFFF) | PAGE_PRESENT;
    vmm_flush_tlb(virt);
}

void vmm_unmap_page(unsigned int *pd, unsigned int virt) {
    unsigned int pd_idx = (virt >> 22) & 0x3FF;
    unsigned int pt_idx = (virt >> 12) & 0x3FF;

    if (!(pd[pd_idx] & PAGE_PRESENT)) return;
    unsigned int *pt = (unsigned int *)(pd[pd_idx] & 0xFFFFF000U);
    pt[pt_idx] = 0;
    vmm_flush_tlb(virt);
}

void vmm_init() {
    unsigned int pd_phys = pmm_alloc_frame();
    if (!pd_phys) {
        serial_print("[VMM] ERROR: failed to allocate kernel page directory\n");
        return;
    }

    kernel_pd = (unsigned int *)pd_phys;
    zero_page(kernel_pd);

    // Identity-map first 8 MB (BIOS, VGA 0xB8000, Kernel 0x10000+, Stack 0x90000, Heap 0x200000)
    for (unsigned int addr = 0; addr < 0x00800000U; addr += PAGE_SIZE) {
        vmm_map_page(kernel_pd, addr, addr, PAGE_PRESENT | PAGE_WRITE);
    }

    vmm_enable_paging((unsigned int)kernel_pd);

    serial_print("[VMM] Paging enabled (8 MB identity-mapped, CR3=");
    serial_print_hex((unsigned int)kernel_pd);
    serial_print(")\n");
}

unsigned int *vmm_get_kernel_pd() {
    return kernel_pd;
}

void vmm_switch_directory(unsigned int pd_phys) {
    vmm_load_cr3(pd_phys);
}
