// Define outb inline assembly function to communicate with hardware ports
static inline void outb(unsigned short port, unsigned char val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

unsigned int timer_ticks = 0;
static unsigned int timer_freq = 100;

void proc_tick();

void timer_init(unsigned int freq_hz) {
    if (freq_hz == 0) freq_hz = 100;
    timer_freq = freq_hz;
    unsigned int divisor = 1193180 / freq_hz;
    outb(0x43, 0x36); // Channel 0, lobyte/hibyte, mode 3 (square wave)
    outb(0x40, (unsigned char)(divisor & 0xFF));
    outb(0x40, (unsigned char)((divisor >> 8) & 0xFF));
}

void timer_handler() {
    timer_ticks++;
    proc_tick();
}

unsigned int timer_get_ticks() {
    return timer_ticks;
}

unsigned int timer_seconds() {
    return timer_ticks / timer_freq;
}

// Get minutes since boot
unsigned int timer_minutes() {
    return timer_seconds() / 60;
}

// Get hours since boot
unsigned int timer_hours() {
    return timer_minutes() / 60;
}

// Get seconds part (0-59)
unsigned int timer_sec_part() {
    return timer_seconds() % 60;
}

// Get minutes part (0-59)
unsigned int timer_min_part() {
    return timer_minutes() % 60;
}

// Get hours part
unsigned int timer_hour_part() {
    return timer_hours();
}
