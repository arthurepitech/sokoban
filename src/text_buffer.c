/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Messages built in a fixed array, truncated rather than overflowed
*/

#include "text.h"

void buffer_init(text_buffer_t *buffer, char *storage, size_t capacity)
{
    buffer->data = storage;
    buffer->capacity = capacity;
    buffer->length = 0;
    if (capacity > 0)
        storage[0] = '\0';
}

void buffer_add_char(text_buffer_t *buffer, char c)
{
    if (buffer->length + 1 >= buffer->capacity)
        return;
    buffer->data[buffer->length] = c;
    buffer->length++;
    buffer->data[buffer->length] = '\0';
}

void buffer_add(text_buffer_t *buffer, const char *text)
{
    for (size_t i = 0; text[i] != '\0'; i++)
        buffer_add_char(buffer, text[i]);
}

void buffer_add_number(text_buffer_t *buffer, size_t number)
{
    char digits[24];
    size_t count = 0;

    do {
        digits[count] = (char)('0' + number % 10);
        number /= 10;
        count++;
    } while (number > 0);
    while (count > 0) {
        count--;
        buffer_add_char(buffer, digits[count]);
    }
}
