#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <errno.h>
#include "telemetry.h"

/* Ряды из карточки варианта 19 в порядке отсчётов. */
void load_test(Series data[])
{
    const Series sample[] = {
        {{{1,41.9f,0}, {2,47.8f,0}, {3,48.3f,0}, {4,48.8f,0}, {5,49.3f,0}}, 5},
        {{{1,57.4f,0}, {2,57.7f,0}, {2,55.4f,0}, {3,53.4f,0},
          {4,51.4f,0}, {4,53.7f,0}, {5,54.8f,0}}, 7},
        {{{1,30.2f,0}, {2,29.5f,0}, {3,34.1f,0}, {4,33.4f,0}, {5,32.6f,0}}, 5}
    };
    int c;
    for (c = 0; c < COMP_COUNT; c++)
        data[c] = sample[c];
}

/* Читаем одно поле до пробела, перевода строки или конца файла. */
static int read_token(FILE *file, char token[])
{
    int ch, n = 0;
    do {
        ch = fgetc(file);
    } while (isspace(ch));
    if (ch == EOF)
        return 0;
    while (ch != EOF && !isspace(ch)) {
        if (n >= 63 || ch == 0)
            return -1;
        token[n++] = (char)ch;
        ch = fgetc(file);
    }
    token[n] = '\0';
    return 1;
}

/* Вставка после всех точек с таким же номером отсчёта. */
static void add_point(Series *row, int time, float x)
{
    int i = row->size;
    while (i > 0 && row->points[i-1].time > time) {
        row->points[i] = row->points[i-1];
        i--;
    }
    row->points[i].time = time;
    row->points[i].x = x;
    row->points[i].q = NAN;
    row->size++;
}

/* Возвращает описание ошибки или NULL при успешном разборе. */
static const char *parse_record(char *stamp, char *code, char *value, Series data[])
{
    int c;
    long time;
    float x;
    char *end;

    errno = 0;
    time = strtol(stamp, &end, 10);
    if (errno || *end || time < 1 || time > MAX_POINTS)
        return "некорректный номер отсчёта";
    if (strcmp(code, "RAM") == 0)
        c = RAM;
    else if (strcmp(code, "TMP") == 0)
        c = TMP;
    else if (strcmp(code, "PWR") == 0)
        c = PWR;
    else
        return "неизвестный компонент";

    errno = 0;
    x = strtof(value, &end);
    if (errno || *end || !isfinite(x) || strpbrk(value, "xX"))
        return "некорректное значение X";
    if ((c == RAM && (x < 0 || x > 100)) ||
        (c == TMP && x < -273.15f) || (c == PWR && x < 0))
        return "значение вне допустимого диапазона";
    if (data[c].size >= MAX_POINTS)
        return "переполнение массива компонента";
    add_point(&data[c], (int)time, x);
    return NULL;
}

/* Вручную вводится по одной тройке на строку. */
int read_manual(Series data[])
{
    Series temp[COMP_COUNT] = {0};
    char line[256], t[64], code[64], value[64], extra;
    int count = 0;
    const char *error;
    puts("Введите каждую запись в виде 1 RAM 41.9. Пустая строка завершает ввод.");
    for (;;) {
        printf("Запись %d: ", count + 1);
        if (!read_line(line, sizeof line)) return 0;
        if (!*line) break;
        if (sscanf(line, "%63s %63s %63s %c", t, code, value, &extra) != 3) {
            puts("Нужны три поля.");
            continue;
        }
        error = parse_record(t, code, value, temp);
        if (error) puts(error);
        else count++;
    }
    if (count) memcpy(data, temp, sizeof temp);
    return count;
}

/* Читаем тройки T K X до конца файла, сохраняя все допустимые записи. */
int read_telemetry(const char *path, Series data[])
{
    FILE *file = fopen(path, "rb");
    Series temp[COMP_COUNT] = {0};
    char stamp[64], code[64], value[64];
    int status, count = 0, bad = 0;
    const char *error;

    if (!file) {
        puts("Не удалось открыть файл.");
        return 0;
    }
    while ((status = read_token(file, stamp)) != 0) {
        if (status < 0 || read_token(file, code) != 1 || read_token(file, value) != 1) {
            puts("Неполная запись или слишком длинное поле. Чтение остановлено.");
            bad++;
            break;
        }
        if (!count && !bad && strncmp(stamp, "\xEF\xBB\xBF", 3) == 0)
            memmove(stamp, stamp + 3, strlen(stamp + 3) + 1);
        error = parse_record(stamp, code, value, temp);
        if (error) {
            printf("Запись %d: %s.\n", count + bad + 1, error);
            bad++;
        } else {
            count++;
        }
    }
    if (ferror(file)) {
        puts("Ошибка чтения.");
        fclose(file);
        return 0;
    }
    fclose(file);
    printf("Принято записей: %d, ошибок: %d.\n", count, bad);
    if (!count) {
        puts(bad ? "Нет корректных записей." : "Пустой файл.");
        return 0;
    }
    memcpy(data, temp, sizeof temp);
    return 1;
}
