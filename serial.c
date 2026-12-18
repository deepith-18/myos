#include "ports.h"
#include "serial.h"

#define COM1_PORT 0x3F8

static int serial_ready = 0;

static inline void serial_outb(unsigned short port, unsigned char val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline unsigned char serial_inb(unsigned short port) {
    unsigned char ret;
    __asm__ volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* Initialize COM1 (16550 UART) at 38400 baud, 8N1 for kernel debug logging. */
void serial_init() {
    serial_outb(COM1_PORT + 1, 0x00); // Disable all interrupts
    serial_outb(COM1_PORT + 3, 0x80); // Enable DLAB (set baud rate divisor)
    serial_outb(COM1_PORT + 0, 0x03); // Divisor = 3 (38400 baud)
    serial_outb(COM1_PORT + 1, 0x00); // High byte
    serial_outb(COM1_PORT + 3, 0x03); // 8 bits, no parity, one stop bit
    serial_outb(COM1_PORT + 2, 0xC7); // Enable FIFO, clear, 14-byte threshold
    serial_outb(COM1_PORT + 4, 0x0B); // IRQs enabled, RTS/DSR set
    serial_ready = 1;
}

static int serial_is_transmit_empty() {
    return serial_inb(COM1_PORT + 5) & 0x20;
}

void serial_putchar(char c) {
    if (!serial_ready) return;
    if (c == '\n') {
        while (!serial_is_transmit_empty());
        serial_outb(COM1_PORT, '\r');
    }
    while (!serial_is_transmit_empty());
    serial_outb(COM1_PORT, (unsigned char)c);
}

void serial_print(const char *str) {
    if (!str) return;
    int i = 0;
    while (str[i]) {
        serial_putchar(str[i]);
        i++;
    }
}

void serial_print_hex(unsigned int val) {
    const char *hex = "0123456789ABCDEF";
    serial_print("0x");
    for (int i = 7; i >= 0; i--) {
        serial_putchar(hex[(val >> (i * 4)) & 0xF]);
    }
}

void serial_print_int(int val) {
    if (val == 0) {
        serial_putchar('0');
        return;
    }
    if (val < 0) {
        serial_putchar('-');
        val = -val;
    }
    char buf[12];
    int i = 0;
    while (val > 0) {
        buf[i++] = '0' + (val % 10);
        val /= 10;
    }
    while (i > 0) {
        serial_putchar(buf[--i]);
    }
}
