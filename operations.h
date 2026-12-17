#ifndef OPERATIONS_H
#define OPERATIONS_H
#include <stdio.h>

/* Файлы открывает и закрывает main. */
int processLines(FILE *input, FILE *output, char command,
                 const char *text, const char *replacement);

#endif
