#include "isaev_tape_copy.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void isaev_check_copy(const char *word)
{
    char result[2 * ISAEV_MAX_INPUT + 2];
    char expected[2 * ISAEV_MAX_INPUT + 2];
    unsigned long steps = 0UL;
    size_t size = strlen(word);
    (void)memcpy(expected, word, size);
    expected[size] = '#';
    (void)memcpy(expected + size + 1U, word, size + 1U);
    assert(isaev_copy_word(word, result, sizeof(result), &steps, 0) == 1);
    assert(strcmp(result, expected) == 0);
    assert(steps > 0UL);
}

int main(void)
{
    unsigned int length;
    unsigned int mask;
    unsigned int digit;
    char word[21];
    char result[42];
    unsigned long steps;

    isaev_check_copy("");
    isaev_check_copy("a");
    isaev_check_copy("b");
    isaev_check_copy("abab");
    isaev_check_copy("aaaabbbb");
    assert(isaev_copy_word("ax", result, sizeof(result), &steps, 0) == 0);

    for (length = 0U; length <= 10U; ++length) {
        unsigned int limit = 1U << length;
        for (mask = 0U; mask < limit; ++mask) {
            for (digit = 0U; digit < length; ++digit) {
                word[digit] = ((mask & (1U << digit)) != 0U) ? 'b' : 'a';
            }
            word[length] = '\0';
            isaev_check_copy(word);
        }
    }
    (void)puts("length,steps_for_a_to_power_n");
    for (length = 1U; length <= 20U; ++length) {
        for (digit = 0U; digit < length; ++digit) {
            word[digit] = 'a';
        }
        word[length] = '\0';
        assert(isaev_copy_word(word, result, sizeof(result), &steps, 0) == 1);
        (void)printf("%u,%lu\n", length, steps);
    }
    (void)puts("PASS: 2047 strings and lengths 1..20");
    return 0;
}
