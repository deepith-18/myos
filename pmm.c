#include "pmm.h"
#include "serial.h"

#define E820_COUNT_ADDR   0x5000
#define E820_ENTRIES_ADDR 0x5004
#define MAX_FRAMES        (32768 * 32) // 4 GB / 4 KB

struct e820_entry {
    unsigned int base_low;
    unsigned int base_high;
    unsigned int length_low;
    unsigned int length_high;
    unsigned int type;
    unsigned int acpi_ext;
} __attribute__((packed));

static unsigned int pmm_bitmap[32768];
static unsigned int total_frames = 0;
static unsigned int used_frames  = 0;
static unsigned int total_kb     = 0;

static inline void bitmap_set(unsigned int frame) {
    if (frame >= MAX_FRAMES) return;
    if (!(pmm_bitmap[frame / 32] & (1U << (frame % 32)))) {
        pmm_bitmap[frame / 32] |= (1U << (frame % 32));
        used_frames++;
    }
}

static inline void bitmap_clear(unsigned int frame) {
    if (frame >= MAX_FRAMES) return;
    if (pmm_bitmap[frame / 32] & (1U << (frame % 32))) {
        pmm_bitmap[frame / 32] &= ~(1U << (frame % 32));
        if (used_frames > 0) used_frames--;
    }
}

static inline int bitmap_test(unsigned int frame) {
    if (frame >= MAX_FRAMES) return 1;
    return (pmm_bitmap[frame / 32] & (1U << (frame % 32))) != 0;
}

static void pmm_mark_region_free(unsigned int base, unsigned int length) {
    unsigned int start_frame = (base + PAGE_SIZE - 1) / PAGE_SIZE;
    unsigned int end_frame   = (base + length) / PAGE_SIZE;
    for (unsigned int f = start_frame; f < end_frame; f++) {
        if (f >= MAX_FRAMES) break;
        if (bitmap_test(f)) {
            bitmap_clear(f);
            total_frames++;
        }
    }
}

static void pmm_mark_region_used(unsigned int base, unsigned int length) {
    unsigned int start_frame = base / PAGE_SIZE;
    unsigned int end_frame   = (base + length + PAGE_SIZE - 1) / PAGE_SIZE;
    for (unsigned int f = start_frame; f < end_frame; f++) {
        if (f >= MAX_FRAMES) break;
        bitmap_set(f);
    }
}

void pmm_init() {
    // Mark all physical frames used by default
    for (int i = 0; i < 32768; i++) {
        pmm_bitmap[i] = 0xFFFFFFFF;
    }
    total_frames = 0;
    used_frames  = MAX_FRAMES;
    total_kb     = 0;

    unsigned int count = *(volatile unsigned int *)E820_COUNT_ADDR;
    if (count > 64) count = 64;
    struct e820_entry *entries = (struct e820_entry *)E820_ENTRIES_ADDR;

    serial_print("[PMM] E820 entries: ");
    serial_print_int((int)count);
    serial_print("\n");

    for (unsigned int i = 0; i < count; i++) {
        if (entries[i].type == 1 && entries[i].base_high == 0) {
            unsigned int base = entries[i].base_low;
            unsigned int len  = entries[i].length_low;

            // Clamp to 32-bit 4 GB address space
            if (entries[i].length_high > 0 || (0xFFFFFFFFU - base) < len) {
                len = 0xFFFFF000U - base;
            }

            total_kb += len / 1024;
            pmm_mark_region_free(base, len);
        }
    }

    // Fallback if BIOS E820 returned 0 entries (assume 16 MB)
    if (count == 0 || total_frames == 0) {
        total_kb = 16 * 1024;
        pmm_mark_region_free(0x100000, 15 * 1024 * 1024);
    }

    // Reserve low 1 MB (BIOS, bootloader, stack 0x90000, VGA 0xB8000, kernel 0x10000)
    pmm_mark_region_used(0x00000000, 0x00100000);

    // Reserve existing 1 MB kernel heap at 0x200000-0x300000
    pmm_mark_region_used(0x00200000, 0x00100000);

    // Recompute used_frames accurately across usable range
    used_frames = 0;
    for (unsigned int f = 0; f < total_frames + 256; f++) {
        if (f < MAX_FRAMES && bitmap_test(f)) used_frames++;
    }

    serial_print("[PMM] Usable RAM: ");
    serial_print_int((int)(total_kb / 1024));
    serial_print(" MB (");
    serial_print_int((int)pmm_get_free_frames());
    serial_print(" free 4KB frames)\n");
}

unsigned int pmm_alloc_frame() {
    for (unsigned int i = 0; i < 32768; i++) {
        if (pmm_bitmap[i] != 0xFFFFFFFF) {
            for (unsigned int bit = 0; bit < 32; bit++) {
                if (!(pmm_bitmap[i] & (1U << bit))) {
                    unsigned int frame = i * 32 + bit;
                    bitmap_set(frame);
                    return frame * PAGE_SIZE;
                }
            }
        }
    }
    return 0; // Out of physical memory
}

void pmm_free_frame(unsigned int phys_addr) {
    unsigned int frame = phys_addr / PAGE_SIZE;
    bitmap_clear(frame);
}

unsigned int pmm_get_total_frames() { return total_frames; }
unsigned int pmm_get_used_frames()  { return used_frames; }
unsigned int pmm_get_free_frames()  {
    unsigned int free = 0;
    for (unsigned int i = 0; i < 32768; i++) {
        if (pmm_bitmap[i] != 0xFFFFFFFF) {
            for (unsigned int bit = 0; bit < 32; bit++) {
                if (!(pmm_bitmap[i] & (1U << bit))) free++;
            }
        }
    }
    return free;
}
unsigned int pmm_get_total_mb() { return total_kb / 1024; }
