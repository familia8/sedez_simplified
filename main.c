#define _POSIX_C_SOURCE 200809L
#include "operations.h"
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int checkArguments(int argc, char *argv[])
{
    if (argc < 3) {
        fprintf(stderr, "Укажи путь к файлу и команду -r, -d, -p или -s.\n");
        return 1;
    }

    const char *command = argv[2];
    if (strcmp(command, "-r") == 0) {
        if (argc != 5) {
            fprintf(stderr, "Для -r нужны текст для поиска и замена.\n");
            return 1;
        }
    } else if (strcmp(command, "-d") == 0 || strcmp(command, "-p") == 0 ||
               strcmp(command, "-s") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Для %s нужен один текстовый аргумент.\n", command);
            return 1;
        }
    } else {
        fprintf(stderr, "Неизвестная команда '%s'.\n", command);
        return 1;
    }

    if ((command[1] == 'r' || command[1] == 'd') && argv[3][0] == '\0') {
        fprintf(stderr, "Текст для поиска не может быть пустым.\n");
        return 1;
    }
    return 0;
}

static FILE *openTempFile(char *name)
{
    /* mkstemp заменяет "XXXXXX" и создаёт новый файл, не затирая чужой. */
    int fd = mkstemp(name);
    if (fd == -1) {
        perror("Не удалось создать временный файл");
        return NULL;
    }

    FILE *output = fdopen(fd, "w");
    if (output == NULL) {
        perror("Не удалось открыть поток для записи");
        close(fd);
        remove(name);
    }
    return output;
}

int main(int argc, char *argv[])
{
    if (checkArguments(argc, argv) != 0) {
        return 1;
    }

    /* При превышении лимита размера файла успеем обработать ошибку записи. */
    if (signal(SIGXFSZ, SIG_IGN) == SIG_ERR) {
        perror("Не удалось настроить обработку ошибки записи");
        return 1;
    }

    const char *path = argv[1];
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        perror(path);
        return 1;
    }

    /* Оставляем папку исходного файла и меняем только имя. */
    char *tempName = malloc(strlen(path) + sizeof(".sed-XXXXXX"));
    if (tempName == NULL) {
        perror("Не хватило памяти");
        fclose(input);
        return 1;
    }
    strcpy(tempName, path);
    char *slash = strrchr(tempName, '/');
    if (slash == NULL) {
        strcpy(tempName, ".sed-XXXXXX");
    } else {
        strcpy(slash + 1, ".sed-XXXXXX");
    }

    FILE *output = openTempFile(tempName);
    if (output == NULL) {
        fclose(input);
        free(tempName);
        return 1;
    }

    /* У команды -r есть замена в argv[4], у остальных там NULL. */
    int error = processLines(input, output, argv[2][1], argv[3], argv[4]);

    struct stat info;
    if (!error && (fstat(fileno(input), &info) != 0 ||
                   fchmod(fileno(output), info.st_mode & 0777) != 0)) {
        perror("Не удалось сохранить права файла");
        error = 1;
    }
    if (fclose(input) != 0) {
        perror("Ошибка закрытия исходного файла");
        error = 1;
    }
    /* Часть данных может записаться только при закрытии потока. */
    if (fclose(output) != 0) {
        perror("Ошибка закрытия временного файла");
        error = 1;
    }

    if (!error && rename(tempName, path) != 0) {
        perror("Не удалось заменить исходный файл");
        error = 1;
    }
    if (error && remove(tempName) != 0) {
        perror("Не удалось удалить временный файл");
    }
    free(tempName);
    return error;
}
