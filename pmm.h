#ifndef PMM_H
#define PMM_H

#define PAGE_SIZE 4096

void pmm_init();
unsigned int pmm_alloc_frame();
void pmm_free_frame(unsigned int phys_addr);

unsigned int pmm_get_total_frames();
unsigned int pmm_get_used_frames();
unsigned int pmm_get_free_frames();
unsigned int pmm_get_total_mb();

#endif
