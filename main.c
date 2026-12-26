#include <stdio.h>
#include <locale.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "telemetry.h"

#include <stdlib.h>
#include <math.h>
#include <string.h>


int main(void)
{
    Series data[COMP_COUNT] = {0};
    Report report;
    int n = 0, k = 1, ready = 0, loaded;
    float limit = LIMIT, new_limit;
    long new_k;
    char line[256], *end;

    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");  /* В телеметрии дроби записаны через точку. */
#ifdef _WIN32
    /* Сохраняем байты UTF-8 при выводе в консоль Windows. */
    setlocale(LC_CTYPE, "C");
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    puts("Контроль облачной инфраструктуры. Вариант 19");
    puts("Анализ RAM, TMP и PWR, поиск инцидентов и расчёт статистики.");
    for (;;) {
        printf("\nПоследний отсчёт: %d, k = %d, L = %.4g%%\n", n, k, limit);
        puts("1. Загрузить тестовый набор\n2. Ввести измерения вручную");
        puts("3. Загрузить файл\n4. Изменить шаг k и порог L");
        puts("5. Выполнить анализ\n6. Показать журнал инцидентов");
        puts("7. Рассчитать статистику\n0. Выход");
        printf("Ваш выбор: ");
        if (!read_line(line, sizeof line) || !strcmp(line, "0"))
            break;
        if (strlen(line) != 1 || line[0] < '1' || line[0] > '7') {
            puts("Нет такого пункта.");
            continue;
        }
        if (line[0] <= '3') {
            if (line[0] == '1') {
                load_test(data);
                loaded = 1;
            } else if (line[0] == '2') {
                loaded = read_manual(data);
            } else {
                printf("Имя файла (Enter для telemetry.txt): ");
                if (!read_line(line, sizeof line)) break;
                loaded = read_telemetry(*line ? line : "telemetry.txt", data);
            }
            if (loaded) {
                n = print_telemetry(data);
                ready = 0;
            } else {
                puts("Данные не изменены.");
            }
        } else if (line[0] == '4') {
            printf("Шаг k (1..99): ");
            if (!read_line(line, sizeof line)) break;
            new_k = strtol(line, &end, 10);
            if (*end || new_k < 1 || new_k >= MAX_POINTS) {
                puts("Недопустимый шаг.");
                continue;
            }
            printf("Порог L в процентах: ");
            if (!read_line(line, sizeof line)) break;
            new_limit = strtof(line, &end);
            if (*end || !isfinite(new_limit) || new_limit <= 0) {
                puts("Недопустимый порог.");
                continue;
            }
            k = (int)new_k;
            limit = new_limit;
            ready = 0;
        } else if (!n) {
            puts("Сначала загрузите данные через пункт 1, 2 или 3.");
        } else if (line[0] == '6') {
            if (ready) print_incidents(&report);
            else puts("Сначала выполните анализ в пункте 5.");
        } else {
            analyze(data, k, limit, &report);
            ready = 1;
            if (line[0] == '5') print_report(data, k, limit, &report);
            else print_statistics(data, n);
        }
    }
    return 0;
}
/* Длинную строку отклоняем целиком. */
int read_line(char line[], int capacity)
{
    int ch;
    fflush(stdout);
    if (!fgets(line, capacity, stdin))
        return 0;
    if (!strchr(line, '\n') && !feof(stdin)) {
        while ((ch = getchar()) != '\n' && ch != EOF) {}
        puts("Слишком длинная строка.");
        return 0;
    }
    line[strcspn(line, "\r\n")] = '\0';
    return 1;
}
