/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: the positions waiting in the search, the most promising first
*/

#include "deadlock_parts.h"

/* SCORE in the high half, so that ties come out in the order they came in. */
void heap_push(analysis_t *analysis, unsigned int score, unsigned int id)
{
    unsigned long long *heap = analysis->heap;
    size_t at = analysis->heap_size++;
    unsigned long long entry = (unsigned long long)score << 32 | id;

    while (at > 0 && heap[(at - 1) / 2] > entry) {
        heap[at] = heap[(at - 1) / 2];
        at = (at - 1) / 2;
    }
    heap[at] = entry;
}

unsigned int heap_pop(analysis_t *analysis)
{
    unsigned long long *heap = analysis->heap;
    unsigned int top = (unsigned int)(heap[0] & 0xffffffffu);
    unsigned long long last = heap[--analysis->heap_size];
    size_t size = analysis->heap_size;
    size_t at = 0;
    size_t child;

    while ((child = 2 * at + 1) < size) {
        if (child + 1 < size && heap[child + 1] < heap[child])
            child++;
        if (heap[child] >= last)
            break;
        heap[at] = heap[child];
        at = child;
    }
    if (size > 0)
        heap[at] = last;
    return top;
}
