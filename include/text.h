/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Strings, numbers and output without the C library's string functions
*/

#ifndef TEXT_H_
    #define TEXT_H_

    #include <stdbool.h>
    #include <stddef.h>

/*
** A message built in a fixed array: anything past its capacity is dropped,
** and the text always ends with a '\0'.
*/
typedef struct text_buffer_s {
    char *data;
    size_t capacity;
    size_t length;
} text_buffer_t;

size_t text_length(const char *text);
bool text_equal(const char *left, const char *right);
bool write_all(int fd, const char *data, size_t length);
bool write_text(int fd, const char *text);

void buffer_init(text_buffer_t *buffer, char *storage, size_t capacity);
void buffer_add(text_buffer_t *buffer, const char *text);
void buffer_add_char(text_buffer_t *buffer, char c);
void buffer_add_number(text_buffer_t *buffer, size_t number);

#endif /* !TEXT_H_ */
