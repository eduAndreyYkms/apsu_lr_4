/** @file isaev_tape_copy.h
 *  Table-driven Turing interpreter for the transformation w -> w#w over {a,b}.
 */
#ifndef ISAEV_TAPE_COPY_H
#define ISAEV_TAPE_COPY_H

#define ISAEV_MAX_INPUT 256

/** Complete a table-driven copy; 1=success, 0=invalid or no transition. */
int isaev_copy_word(const char *input, char *output, unsigned int output_size,
                    unsigned long *executed_steps, int trace);

#endif
