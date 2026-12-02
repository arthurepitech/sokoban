/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: makes the Nth malloc of the code under test return NULL
*/

#ifndef FAIL_MALLOC_H_
    #define FAIL_MALLOC_H_

/* The next SUCCESSES calls to malloc work, the one after returns NULL. */
void fail_malloc_after(int successes);

#endif /* !FAIL_MALLOC_H_ */
