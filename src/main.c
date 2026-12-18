#include "isaev_tape_copy.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    char result[2 * ISAEV_MAX_INPUT + 2];
    unsigned long steps;
    int trace;
    if ((argc < 2) || (argc > 3)) {
        (void)fputs("Usage: isaev_turing <word> [--trace]\n", stderr);
        return 2;
    }
    trace = (argc == 3) && (strcmp(argv[2], "--trace") == 0);
    if ((argc == 3) && !trace) {
        return 2;
    }
    if (!isaev_copy_word(argv[1], result, sizeof(result), &steps, trace)) {
        (void)fputs("REJECT: invalid word or machine transition\n", stderr);
        return 1;
    }
    (void)printf("%s -> %s (%lu steps)\n", argv[1], result, steps);
    return 0;
}
