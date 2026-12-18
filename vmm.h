#ifndef VMM_H
#define VMM_H

#define PAGE_PRESENT 0x01
#define PAGE_WRITE   0x02
#define PAGE_USER    0x04

void vmm_init();
void vmm_map_page(unsigned int *pd, unsigned int virt, unsigned int phys, unsigned int flags);
void vmm_unmap_page(unsigned int *pd, unsigned int virt);
unsigned int *vmm_get_kernel_pd();
void vmm_switch_directory(unsigned int pd_phys);

#endif
