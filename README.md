# DeepithOS 🖥️

A 32-bit x86 operating system built from scratch in **Assembly** and **C** — evolving from a 512-byte bootloader into a full preemptive, virtual-memory operating system.

---

## 🛠️ Tech Stack

| Tool | Purpose |
|------|---------|
| **NASM** | Assembler for bootloader, kernel entry, and IDT/ISR/IRQ stubs |
| **GCC (`-m32`)** | Freestanding 32-bit C compiler for the kernel |
| **LD (`elf_i386`)** | Linker combining Assembly and C into `kernel.bin` |
| **Make** | Automated build and QEMU launch (`Makefile`) |
| **QEMU** | x86_64 virtual machine for running and serial-debugging `os.bin` |

---

## 📁 Project Structure

```text
myos/
├── boot.asm          # 512-byte MBR bootloader (BIOS INT 13h, GDT, 32-bit Protected Mode)
├── kernel_entry.asm  # Protected Mode entry stub -> kernel_main()
├── idt.asm           # ISR 0-31 and IRQ 0-15 assembly stubs + lidt loader
├── linker.ld         # Kernel memory layout (linked at 0x10000)
├── Makefile          # Build & QEMU run targets
│
├── kernel.c          # Kernel entry, VGA 80x25 text driver, login flow
├── serial.h / .c     # COM1 (0x3F8) UART serial debug console
├── idt.c / pic.c     # 256-entry IDT, Kernel Panic dump, 8259 PIC remap & EOI
├── timer.c           # 100 Hz PIT timer (IRQ0) and uptime helpers
├── keyboard.c        # Interrupt-driven PS/2 keyboard (IRQ1 ring buffer, Shift/Caps)
├── ports.h / .c      # x86 port I/O helpers
│
├── memory.c          # Linked-list kernel heap (kmalloc / kfree at 0x200000)
├── process.c         # Process table & tick tracking (proc_spawn / proc_kill)
├── fs.c              # In-memory filesystem (create, read, write, append, rename, delete)
├── users.c           # Multi-user authentication & account management
├── sysinfo.c         # CPUID vendor/family/model detection
│
└── shell.c           # Interactive shell + built-in apps:
    ├── editor.c      #   Text editor with save/load
    ├── top.c         #   Live process & memory monitor
    ├── clock.c       #   Live uptime clock
    ├── snake.c       #   Snake game
    └── art.c         #   ASCII art viewer
```

---

## 🚀 Build & Run

### Requirements

**Arch Linux:**
```bash
sudo pacman -S nasm gcc make qemu-system-x86 qemu-ui-sdl qemu-ui-opengl
```

**Fedora:**
```bash
sudo dnf install nasm gcc make qemu-system-x86
```

**Ubuntu / Debian:**
```bash
sudo apt install nasm gcc-multilib make qemu-system-x86
```

### Build & Launch

```bash
cd myos
make clean && make
make run
```

**Headless Serial Debug Mode** (prints COM1 kernel logs directly in your terminal):
```bash
qemu-system-x86_64 -drive format=raw,file=os.bin -display none -serial stdio
```

---

## 🧠 Architecture & Memory Layout

```text
BIOS (0x7C00)
 └─→ boot.asm (loads kernel to 0x10000, sets GDT, enters 32-bit Protected Mode)
      └─→ kernel_entry.asm ─→ kernel_main()
           ├─→ serial_init()     (COM1 0x3F8 @ 38400 baud)
           ├─→ mem_init()        (1 MB heap @ 0x200000)
           ├─→ fs_init()         (in-RAM file table)
           ├─→ proc_init()       (PID 1 kernel process)
           ├─→ idt_init()        (ISR 0-31 + IRQ 0-15 + PIC remap)
           ├─→ timer_init(100)   (100 Hz PIT)
           └─→ login & shell     (VGA 0xB8000 + IRQ1 keyboard ring buffer)
```

| Address | Purpose |
|---------|---------|
| `0x7C00` | Bootloader (`boot.bin`) |
| `0x10000` | Kernel (`kernel.bin`) |
| `0x90000` | Kernel stack (`ESP`) |
| `0xB8000` | VGA 80×25 text buffer |
| `0x200000` | Kernel heap (`1 MB`) |

---

## ✅ Implemented Features

- **Boot & CPU:** 512-byte MBR bootloader, GDT, 32-bit Protected Mode, `CPUID` detection
- **Interrupts & Debugging:** Full `ISR 0–31` CPU exception handlers with `[KERNEL PANIC]` register dump (including `CR2` on Page Faults), `IRQ 0–15` remapping, and `COM1` serial logging
- **Hardware Drivers:** 100 Hz PIT timer, interrupt-driven PS/2 keyboard (`IRQ1` 256-byte ring buffer, Shift, Caps Lock, arrow keys), VGA text mode with hardware cursor & scrolling
- **Kernel Subsystems:** `kmalloc`/`kfree` heap allocator, process table, in-memory filesystem, multi-user login (`deepith` / `deepith`)
- **Shell & Apps:** Interactive shell with tab completion, command history, color themes, calculator, `editor`, `top`, `clock`, `snake`, `sysinfo`, and `art`

---

## 🗺️ Roadmap to a Full OS

- [x] **Phase 1 (Day 32):** COM1 serial debug console, full `ISR 0–31` panic handler, 100 Hz PIT, `IRQ1` keyboard ring buffer
- [ ] **Phase 2:** 2-stage LBA bootloader, `INT 15h E820` RAM map, Physical Memory Manager (PMM) & Higher-Half Paging (VMM)
- [ ] **Phase 3:** Preemptive multitasking (`switch_to.asm` context switching + Round-Robin scheduler)
- [ ] **Phase 4:** Ring-3 User Space, TSS, `INT 0x80` syscall ABI, and ELF32 binary loader
- [ ] **Phase 5:** ATA PIO disk driver, VFS layer, and persistent `ext2` / `FAT32` filesystem

---

## 👤 Author

**Deepith N** — Building an operating system from scratch, one day at a time.

## 📜 License

Open source under the [MIT License](LICENSE).
