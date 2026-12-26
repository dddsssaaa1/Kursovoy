#include <stdio.h>
#include <math.h>
#include "telemetry.h"

static const char *state_name(int state)
{
    if (state == ST_UNKNOWN)
        return "н/д";
    return state == ST_ALARM ? "ТРЕВОГА" : "НОРМА";
}

void print_report(const Series data[], int k, float limit, const Report *report)
{
    const char *names[] = {"RAM", "TMP", "PWR"};
    int c, i;
    const Point *p;
    const Step *s;

    printf("\nk = %d, L = %.4g%%\n", k, limit);
    puts("Код     t          X       Q, %    Состояние");
    for (c = 0; c < COMP_COUNT; c++) {
        for (i = 0; i < data[c].size; i++) {
            p = &data[c].points[i];
            printf("%s %5d %10.6g ", names[c], p->time, p->x);
            if (i < k)
                puts("         -    нет истории");
            else if (!isfinite(p->q))
                puts("         -    нулевой знаменатель");
            else
                printf("%+10.2f    %s\n", p->q, state_name(check_state(p->q, limit)));
        }
    }
    puts("\n    t\tRAM\tTMP\tPWR\tИнцидент");
    for (i = 1; i <= report->size; i++) {
        s = &report->steps[i];
        if (!s->time) continue;
        printf("%5d", s->time);
        for (c = 0; c < COMP_COUNT; c++)
            printf("\t%s", state_name(s->state[c]));
        printf("\t%s\n", check_incident(s->state) ? "да" : "нет");
    }
    printf("Ошибок расчёта: %d, тревог по компонентам: %d\n", report->errors, report->alarms);
    print_incidents(report);
}

void print_incidents(const Report *report)
{
    int i;
    const Incident *event;
    printf("\nИнцидентов: %d\n", report->count);
    for (i = 0; i < report->count; i++) {
        event = &report->incidents[i];
        printf("t = %d, тип %d, проблемных %d, Q = %+.2f%%\n",
               event->time, event->type, event->count, event->value);
    }
}

/* Печатаем пары (отсчёт, значение) и возвращаем последний отсчёт. */
int print_telemetry(const Series data[])
{
    const char *names[] = {"RAM", "TMP", "PWR"};
    int c, i, last = 0, missing = 0;
    int seen[MAX_POINTS + 1][COMP_COUNT] = {0};
    for (c = 0; c < COMP_COUNT; c++) {
        printf("%s (%d):", names[c], data[c].size);
        for (i = 0; i < data[c].size; i++) {
            const Point *p = &data[c].points[i];
            printf(" [%d]%.6g", p->time, p->x);
            seen[p->time][c] = 1;
            if (p->time > last) last = p->time;
        }
        puts("");
    }
    for (i = 1; i <= last; i++)
        if (!seen[i][RAM] || !seen[i][TMP] || !seen[i][PWR])
            missing++;
    if (missing) printf("Неполных отсчётов: %d. Пропуски исключены.\n", missing);
    return last;
}

void print_statistics(const Series data[], int n)
{
    const char *names[] = {"RAM", "TMP", "PWR"};
    Stats raw[COMP_COUNT], a, b;
    int q, c, j;
    for (q = 0; q <= 1; q++) {
        puts(q ? "\nСтатистика Q (%)" : "\nСтатистика X");
        puts("Код    N   Среднее       Min       Max    Размах      V, %");
        for (c = 0; c < COMP_COUNT; c++) {
            a = calc_stats(&data[c], q, 1, n);
            if (!q) raw[c] = a;
            if (a.n)
                printf("%s %4d%10.2f%10.2f%10.2f%10.2f%10.2f\n",
                       names[c], a.n, a.mean, a.min, a.max, a.range, a.cv);
            else
                printf("%s    нет данных\n", names[c]);
        }
    }
    puts("\nСравнение частей интервала по X");
    for (c = 0; c < COMP_COUNT; c++) {
        a = calc_stats(&data[c], 0, 1, n/2);
        b = calc_stats(&data[c], 0, n/2 + 1, n);
        if (a.n && b.n)
            printf("%s: %.2f -> %.2f, изменение %+.2f\n", names[c], a.mean, b.mean, b.mean-a.mean);
        else
            printf("%s: недостаточно данных\n", names[c]);
    }
    puts("\nЧисленное сравнение средних X (единицы различаются)");
    for (c = 0; c < COMP_COUNT; c++)
        for (j = c+1; j < COMP_COUNT; j++)
            if (raw[c].n && raw[j].n)
                printf("%s / %s: %.2f и %.2f, разность %+.2f\n",
                       names[c], names[j], raw[c].mean, raw[j].mean, raw[c].mean-raw[j].mean);
}
