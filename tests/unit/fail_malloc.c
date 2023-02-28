/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: makes the Nth malloc of the code under test return NULL
*/

#include <stddef.h>
#include "fail_malloc.h"

void *__real_malloc(size_t size);
void *__wrap_malloc(size_t size);

static int countdown = -1;

void fail_malloc_after(int successes)
{
    countdown = successes;
}

/* Linked with -Wl,--wrap=malloc: only the objects of the tests go through it. */
void *__wrap_malloc(size_t size)
{
    if (countdown == 0) {
        countdown = -1;
        return NULL;
    }
    if (countdown > 0)
        countdown--;
    return __real_malloc(size);
}
