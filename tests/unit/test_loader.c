/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: reading the map file, and why it may not be read
*/

#include <criterion/criterion.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include "loader.h"
#include "text.h"

static char directory[] = "/tmp/my_sokoban_loader_XXXXXX";

static void make_directory(void)
{
    cr_assert_not_null(mkdtemp(directory));
}

static void remove_directory(void)
{
    char command[128];

    snprintf(command, sizeof(command), "rm -rf %s", directory);
    cr_assert_eq(system(command), 0);
}

TestSuite(loader, .init = make_directory, .fini = remove_directory);

static void path_of(const char *name, char *path)
{
    snprintf(path, 128, "%s/%s", directory, name);
}

static void write_file(const char *path, const char *content, size_t length)
{
    FILE *file = fopen(path, "w");

    cr_assert_not_null(file);
    cr_assert_eq(fwrite(content, 1, length, file), length);
    fclose(file);
}

static void expect_text(const char *content, size_t length)
{
    char path[128];
    char *text;
    size_t read;

    path_of("map", path);
    write_file(path, content, length);
    cr_assert_eq(load_file(path, &text, &read), LOAD_OK);
    cr_assert_eq(read, length);
    for (size_t i = 0; i < length; i++)
        cr_assert_eq(text[i], content[i], "byte %zu", i);
    free(text);
}

Test(loader, reads_the_whole_file)
{
    expect_text("#####\n#PXO#\n#####\n", 18);
    expect_text("#####\n#PXO#\n#####", 17);
    expect_text("", 0);
    expect_text("#P\0XO#\n\n\n", 9);
}

Test(loader, reads_long_lines)
{
    size_t length = 100000;
    char *content = malloc(length);

    cr_assert_not_null(content);
    for (size_t i = 0; i < length; i++)
        content[i] = i % 1000 == 999 ? '\n' : '#';
    expect_text(content, length);
    free(content);
}

Test(loader, tells_why_a_path_is_not_a_map)
{
    char path[128];
    char *text = (char *)1;
    size_t length = 1;

    path_of("missing", path);
    cr_assert_eq(load_file(path, &text, &length), LOAD_NOT_FOUND);
    cr_assert_null(text);
    cr_assert_eq(length, 0);
    cr_assert_eq(load_file(directory, &text, &length), LOAD_DIRECTORY);
    cr_assert_eq(load_file("/dev/null", &text, &length), LOAD_NOT_REGULAR);
    path_of("missing/map", path);
    cr_assert_eq(load_file(path, &text, &length), LOAD_NOT_FOUND);
}

Test(loader, refuses_a_file_larger_than_any_map)
{
    char path[128];
    char *text;
    size_t length;
    int fd;

    path_of("huge", path);
    fd = open(path, O_WRONLY | O_CREAT, 0600);
    cr_assert_geq(fd, 0);
    cr_assert_eq(ftruncate(fd, (off_t)LOAD_MAX_BYTES + 1), 0);
    close(fd);
    cr_assert_eq(load_file(path, &text, &length), LOAD_TOO_LARGE);
}

/* /proc files say they are empty, then give text: the size check catches it. */
Test(loader, notices_a_file_that_is_not_what_stat_said)
{
    char *text;
    size_t length;

    cr_assert_eq(load_file("/proc/self/status", &text, &length),
        LOAD_READ_FAILED);
    cr_assert_null(text);
}

Test(loader, refuses_a_file_it_cannot_open)
{
    char path[128];
    char *text;
    size_t length;

    if (geteuid() == 0)
        cr_skip_test("root may read any file");
    path_of("locked", path);
    write_file(path, "#PXO#\n", 6);
    cr_assert_eq(chmod(path, 0), 0);
    cr_assert_eq(load_file(path, &text, &length), LOAD_UNREADABLE);
}

Test(loader, describes_every_status)
{
    cr_assert_str_eq(load_describe(LOAD_NOT_FOUND),
        "no such file, or no permission to reach it");
    cr_assert_str_eq(load_describe(LOAD_DIRECTORY),
        "this is a directory, not a map file");
    cr_assert_str_eq(load_describe(LOAD_NOT_REGULAR), "not a regular file");
    cr_assert_str_eq(load_describe(LOAD_TOO_LARGE),
        "the file is too large to be a map");
    cr_assert_str_eq(load_describe(LOAD_UNREADABLE),
        "the file cannot be opened for reading");
    cr_assert_str_eq(load_describe(LOAD_READ_FAILED),
        "the file could not be read to its end");
    cr_assert_str_eq(load_describe(LOAD_NO_MEMORY),
        "not enough memory to read the file");
    cr_assert_str_eq(load_describe(LOAD_OK), "the file was read");
}
