#include "ports.h"

#define KEYBOARD_PORT   0x60
#define KEYBOARD_STATUS 0x64
#define KBD_BUF_SIZE    256

// State variables
static int shift_pressed = 0;
static int caps_lock = 0;

// Interrupt-driven circular ring buffer
static volatile char kbd_buf[KBD_BUF_SIZE];
static volatile unsigned int kbd_head = 0;
static volatile unsigned int kbd_tail = 0;

unsigned char port_read(unsigned short port) {
    unsigned char result;
    __asm__ volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

// Normal keys
static char scancode_map[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ',
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, // 0x48 Up Arrow
    0, 0, 0,
    3, // 0x4B Left Arrow
    0,
    4, // 0x4D Right Arrow
    0, 0,
    2  // 0x50 Down Arrow
};

// Shifted keys (for symbols like !@# and capital letters)
static char scancode_shift_map[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0,
    '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' '
};

static char decode_scancode(unsigned char scancode) {
    // Handle key releases (Break Codes)
    if (scancode & 0x80) {
        unsigned char released = scancode & 0x7F;
        if (released == 0x2A || released == 0x36) {
            shift_pressed = 0;
        }
        return 0;
    }

    // Shift press
    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = 1;
        return 0;
    }

    // Caps Lock toggle
    if (scancode == 0x3A) {
        caps_lock = !caps_lock;
        return 0;
    }

    if (scancode < 128) {
        char c = shift_pressed ? scancode_shift_map[scancode] : scancode_map[scancode];

        if (caps_lock && c >= 'a' && c <= 'z') {
            if (!shift_pressed) c -= 32;
        } else if (caps_lock && c >= 'A' && c <= 'Z') {
            if (shift_pressed) c += 32;
        }
        return c;
    }

    return 0;
}

// Called from IRQ1 in idt.c
void keyboard_handler() {
    if (!(port_read(KEYBOARD_STATUS) & 0x01)) return;
    unsigned char scancode = port_read(KEYBOARD_PORT);
    char c = decode_scancode(scancode);
    if (c != 0) {
        unsigned int next_head = (kbd_head + 1) % KBD_BUF_SIZE;
        if (next_head != kbd_tail) {
            kbd_buf[kbd_head] = c;
            kbd_head = next_head;
        }
    }
}

int keyboard_has_key() {
    return kbd_head != kbd_tail;
}

char keyboard_read() {
    if (kbd_head == kbd_tail) return 0;
    char c = kbd_buf[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUF_SIZE;
    return c;
}
