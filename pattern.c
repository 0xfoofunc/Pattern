/*
 * Compiler: gcc (Debian 14.2.0-19) 14.2.0
 * Build: gcc -std=c11 -O2 -Wall -Wextra -o pattern pattern.c
 * Tested on: Linux debian 6.12.113+deb13-amd64
 */

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <stdlib.h>

#define MAX_PATTERN_SIZE  20280
#define MAX_ADDRESS_BYTES 32

const char *program_name;

static int hex_value(char c)
{
    if (isdigit((unsigned char)c))
    {
        return c - '0';
    }

    return tolower((unsigned char)c) - 'a' + 10;
}

static void print_usage(FILE *stream)
{
    fprintf(stream, "Usage: %s --size SIZE\n", program_name);
    fprintf(stream, "       %s --address ADDRESS\n\n", program_name);
    fprintf(stream, "Options:\n");
    fprintf(stream, "   --size SIZE          generate a cyclic pattern of SIZE bytes (1-%d)\n", MAX_PATTERN_SIZE);
    fprintf(stream, "   --address ADDRESS    print the offset of ADDRESS within the pattern\n");
    fprintf(stream, "   --help               display this help and exit\n");
}

static void generate_pattern(char *buffer)
{
    size_t pos = 0;

    for (char upper = 'A'; upper <= 'Z'; upper++)
    {
        for (char lower = 'a'; lower <= 'z'; lower++)
        {
            for (char digit = '0'; digit <= '9'; digit++)
            {
                buffer[pos] = upper;
                buffer[pos + 1] = lower;
                buffer[pos + 2] = digit;
                pos += 3;
            }
        }
    }
}

static bool parse_address(const char *text, uint8_t *bytes, size_t capacity, size_t *byte_count)
{
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
    {
        text += 2;
    }

    size_t length = strlen(text);

    if (length == 0)
    {
        return false;
    }

    size_t count = (length + 1) / 2;

    if (count > capacity)
    {
        return false;
    }

    size_t pos = length;

    for (size_t i = 0; i < count; i++)
    {
        char high_digit;
        char low_digit;

        if (pos >= 2)
        {
            high_digit = text[pos - 2];
            low_digit = text[pos - 1];
            pos -= 2;
        }
        else
        {
            high_digit = '0';
            low_digit = text[pos - 1];
            pos -= 1;
        }

        if (!isxdigit((unsigned char)high_digit) || !isxdigit((unsigned char)low_digit))
        {
            return false;
        }

        bytes[i] = (uint8_t)((hex_value(high_digit) << 4) | hex_value(low_digit));
    }

    *byte_count = count;
    return true;
}

static long parse_positive_number(const char *text, long max_value)
{
    char *end = NULL;
    errno = 0;
    long value = strtol(text, &end, 10);

    if (*end != '\0' || errno == ERANGE || value <= 0 || value > max_value)
    {
        return -1;
    }

    return value;
}

static int run_size(const char *size_text)
{
    long size = parse_positive_number(size_text, MAX_PATTERN_SIZE);

    if (size < 0)
    {
        fprintf(stderr, "Invalid SIZE '%s' (expected an integer from 1 to %d)\n", size_text, MAX_PATTERN_SIZE);
        return EXIT_FAILURE;
    }

    static char pattern[MAX_PATTERN_SIZE];

    generate_pattern(pattern);
    printf("%.*s\n", (int)size, pattern);
    return EXIT_SUCCESS;
}

static int run_address(const char *address_text)
{
    uint8_t needle[MAX_ADDRESS_BYTES];
    size_t needle_len;

    if (!parse_address(address_text, needle, sizeof(needle), &needle_len))
    {
        fprintf(stderr, "Invalid ADDRESS '%s' (expected hexadecimal)\n", address_text);
        return EXIT_FAILURE;
    }

    static char pattern[MAX_PATTERN_SIZE];

    generate_pattern(pattern);

    for (size_t i = 0; i + needle_len <= MAX_PATTERN_SIZE; i++)
    {
        if (memcmp(pattern + i, needle, needle_len) == 0)
        {
            printf("%zu\n", i);
            return EXIT_SUCCESS;
        }
    }

    fprintf(stderr, "ADDRESS '%s' was not found in the pattern\n", address_text);
    return EXIT_FAILURE;
}

int main(int argc, char **argv)
{
    program_name = argv[0];

    if (argc >= 2 && strcmp(argv[1], "--help") == 0)
    {
        print_usage(stdout);
        return EXIT_SUCCESS;
    }

    if (argc != 3)
    {
        print_usage(stderr);
        return EXIT_FAILURE;
    }

    if (strcmp(argv[1], "--size") == 0)
    {
        return run_size(argv[2]);
    }

    if (strcmp(argv[1], "--address") == 0)
    {
        return run_address(argv[2]);
    }

    print_usage(stderr);
    return EXIT_FAILURE;
}
