#define _POSIX_C_SOURCE 200809L
#include "operations.h"
#include <stdlib.h>
#include <string.h>

static void replaceText(FILE *output, char *line, const char *oldText,
                        const char *newText)
{
    const size_t length = strlen(oldText);
    char *found = strstr(line, oldText);

    while (found != NULL) {
        /* Теперь fputs напечатает только часть до совпадения. */
        *found = '\0';
        fputs(line, output);
        fputs(newText, output);

        /* Продолжаем за старым текстом. Вставку повторно не ищем. */
        line = found + length;
        found = strstr(line, oldText);
    }
    fputs(line, output);
}

int processLines(FILE *input, FILE *output, char command,
                 const char *text, const char *replacement)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int error = 0;

    while ((length = getline(&line, &capacity, input)) != -1) {
        if (strlen(line) != (size_t)length) {
            fprintf(stderr, "В файле есть нулевой байт. Нужен текстовый файл.\n");
            error = 1;
            break;
        }

        /* У последней строки перевода строки может не быть. */
        const int hasNewline = line[length - 1] == '\n';
        if (hasNewline) {
            line[length - 1] = '\0';
        }

        switch (command) {
            case 'r':
                replaceText(output, line, text, replacement);
                break;
            case 'd':
                if (strstr(line, text) != NULL) {
                    /* Пропускаем всю строку вместе с её переводом. */
                    continue;
                }
                fputs(line, output);
                break;
            case 'p':
                fputs(text, output);
                fputs(line, output);
                break;
            case 's':
                fputs(line, output);
                fputs(text, output);
                break;
        }

        if (hasNewline) {
            fputc('\n', output);
        }
        if (ferror(output)) {
            perror("Ошибка записи");
            error = 1;
            break;
        }
    }

    if (!error && (ferror(input) || !feof(input))) {
        perror("Ошибка чтения");
        error = 1;
    }
    free(line);
    return error;
}
