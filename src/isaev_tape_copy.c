#include "isaev_tape_copy.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define ISAEV_TAPE_SIZE 1024
#define ISAEV_TAPE_ORIGIN 16
#define ISAEV_STEP_LIMIT 2000000UL

typedef enum IsaevCopyState {
    ISA_SEEK_END,
    ISA_RETURN_HOME,
    ISA_FIND_SOURCE,
    ISA_TO_SEPARATOR_A,
    ISA_TO_SEPARATOR_B,
    ISA_APPEND_A,
    ISA_APPEND_B,
    ISA_RETURN_FOR_RESTORE,
    ISA_RESTORE_SOURCE,
    ISA_HALT,
    ISA_REJECT
} IsaevCopyState;

typedef struct IsaevTapeCommand {
    IsaevCopyState current;
    char scanned;
    char written;
    int shift;
    IsaevCopyState next;
} IsaevTapeCommand;

/* The single transition table is also reproduced in docs/REPORT.md. */
static const IsaevTapeCommand isaev_copy_rules[] = {
    {ISA_SEEK_END, 'a', 'a', 1, ISA_SEEK_END},
    {ISA_SEEK_END, 'b', 'b', 1, ISA_SEEK_END},
    {ISA_SEEK_END, '_', '#', -1, ISA_RETURN_HOME},

    {ISA_RETURN_HOME, 'a', 'a', -1, ISA_RETURN_HOME},
    {ISA_RETURN_HOME, 'b', 'b', -1, ISA_RETURN_HOME},
    {ISA_RETURN_HOME, 'A', 'A', -1, ISA_RETURN_HOME},
    {ISA_RETURN_HOME, 'B', 'B', -1, ISA_RETURN_HOME},
    {ISA_RETURN_HOME, '#', '#', -1, ISA_RETURN_HOME},
    {ISA_RETURN_HOME, '_', '_', 1, ISA_FIND_SOURCE},

    {ISA_FIND_SOURCE, 'A', 'A', 1, ISA_FIND_SOURCE},
    {ISA_FIND_SOURCE, 'B', 'B', 1, ISA_FIND_SOURCE},
    {ISA_FIND_SOURCE, 'a', 'A', 1, ISA_TO_SEPARATOR_A},
    {ISA_FIND_SOURCE, 'b', 'B', 1, ISA_TO_SEPARATOR_B},
    {ISA_FIND_SOURCE, '#', '#', -1, ISA_RETURN_FOR_RESTORE},

    {ISA_TO_SEPARATOR_A, 'a', 'a', 1, ISA_TO_SEPARATOR_A},
    {ISA_TO_SEPARATOR_A, 'b', 'b', 1, ISA_TO_SEPARATOR_A},
    {ISA_TO_SEPARATOR_A, 'A', 'A', 1, ISA_TO_SEPARATOR_A},
    {ISA_TO_SEPARATOR_A, 'B', 'B', 1, ISA_TO_SEPARATOR_A},
    {ISA_TO_SEPARATOR_A, '#', '#', 1, ISA_APPEND_A},

    {ISA_TO_SEPARATOR_B, 'a', 'a', 1, ISA_TO_SEPARATOR_B},
    {ISA_TO_SEPARATOR_B, 'b', 'b', 1, ISA_TO_SEPARATOR_B},
    {ISA_TO_SEPARATOR_B, 'A', 'A', 1, ISA_TO_SEPARATOR_B},
    {ISA_TO_SEPARATOR_B, 'B', 'B', 1, ISA_TO_SEPARATOR_B},
    {ISA_TO_SEPARATOR_B, '#', '#', 1, ISA_APPEND_B},

    {ISA_APPEND_A, 'a', 'a', 1, ISA_APPEND_A},
    {ISA_APPEND_A, 'b', 'b', 1, ISA_APPEND_A},
    {ISA_APPEND_A, '_', 'a', -1, ISA_RETURN_HOME},

    {ISA_APPEND_B, 'a', 'a', 1, ISA_APPEND_B},
    {ISA_APPEND_B, 'b', 'b', 1, ISA_APPEND_B},
    {ISA_APPEND_B, '_', 'b', -1, ISA_RETURN_HOME},

    {ISA_RETURN_FOR_RESTORE, 'a', 'a', -1, ISA_RETURN_FOR_RESTORE},
    {ISA_RETURN_FOR_RESTORE, 'b', 'b', -1, ISA_RETURN_FOR_RESTORE},
    {ISA_RETURN_FOR_RESTORE, 'A', 'A', -1, ISA_RETURN_FOR_RESTORE},
    {ISA_RETURN_FOR_RESTORE, 'B', 'B', -1, ISA_RETURN_FOR_RESTORE},
    {ISA_RETURN_FOR_RESTORE, '_', '_', 1, ISA_RESTORE_SOURCE},

    {ISA_RESTORE_SOURCE, 'A', 'a', 1, ISA_RESTORE_SOURCE},
    {ISA_RESTORE_SOURCE, 'B', 'b', 1, ISA_RESTORE_SOURCE},
    {ISA_RESTORE_SOURCE, 'a', 'a', 1, ISA_RESTORE_SOURCE},
    {ISA_RESTORE_SOURCE, 'b', 'b', 1, ISA_RESTORE_SOURCE},
    {ISA_RESTORE_SOURCE, '#', '#', 0, ISA_HALT}
};

static int isaev_one_tape_step(char *cells, unsigned int *head, IsaevCopyState *state)
{
    size_t index;
    for (index = 0U; index < sizeof(isaev_copy_rules) / sizeof(isaev_copy_rules[0]);
         ++index) {
        const IsaevTapeCommand *rule = &isaev_copy_rules[index];
        if ((rule->current == *state) && (rule->scanned == cells[*head])) {
            int next_head = (int)*head + rule->shift;
            if ((next_head < 0) || (next_head >= ISAEV_TAPE_SIZE)) {
                *state = ISA_REJECT;
                return 0;
            }
            cells[*head] = rule->written;
            *head = (unsigned int)next_head;
            *state = rule->next;
            return 1;
        }
    }
    *state = ISA_REJECT;
    return 0;
}

int isaev_copy_word(const char *input, char *output, unsigned int output_size,
                    unsigned long *executed_steps, int trace)
{
    char cells[ISAEV_TAPE_SIZE];
    unsigned int head;
    unsigned int length;
    unsigned int index;
    unsigned int output_length;
    unsigned long steps;
    IsaevCopyState current;

    if ((input == NULL) || (output == NULL) || (executed_steps == NULL)) {
        return 0;
    }
    length = (unsigned int)strlen(input);
    if ((length > ISAEV_MAX_INPUT) || (output_size < (2U * length + 2U))) {
        return 0;
    }
    for (index = 0U; index < length; ++index) {
        if ((input[index] != 'a') && (input[index] != 'b')) {
            return 0;
        }
    }
    (void)memset(cells, '_', sizeof(cells));
    (void)memcpy(cells + ISAEV_TAPE_ORIGIN, input, length);
    head = ISAEV_TAPE_ORIGIN;
    current = ISA_SEEK_END;
    steps = 0UL;
    while ((current != ISA_HALT) && (current != ISA_REJECT) &&
           (steps < ISAEV_STEP_LIMIT)) {
        if (trace != 0) {
            (void)printf("t=%lu state=%d head=%d reads=%c\n", steps,
                         (int)current, (int)head - ISAEV_TAPE_ORIGIN, cells[head]);
        }
        if (!isaev_one_tape_step(cells, &head, &current)) {
            return 0;
        }
        ++steps;
    }
    if (current != ISA_HALT) {
        return 0;
    }
    *executed_steps = steps;
    output_length = 2U * length + 1U;
    (void)memcpy(output, cells + ISAEV_TAPE_ORIGIN, output_length);
    output[output_length] = '\0';
    return 1;
}
