#ifndef SERIAL_H
#define SERIAL_H

void serial_init();
void serial_putchar(char c);
void serial_print(const char *str);
void serial_print_hex(unsigned int val);
void serial_print_int(int val);

#endif
