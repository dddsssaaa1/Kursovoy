#include <math.h>
#include "telemetry.h"

/* Симметрированное изменение в процентах. */
float calc_q(float current, float previous)
{
    double mean = (fabs((double)current) + fabs((double)previous)) / 2.0;
    if (mean == 0)
        return NAN;
    return (float)(100.0 * ((double)current - previous) / mean);
}

int check_state(float q, float limit)
{
    if (!isfinite(q))
        return ST_UNKNOWN;
    return fabsf(q) > limit ? ST_ALARM : ST_NORM;
}

/* При отсутствии оценки нельзя подтвердить норму. */
int check_incident(const int state[])
{
    int r = state[RAM], t = state[TMP], p = state[PWR];
    if (r == ST_UNKNOWN || t == ST_UNKNOWN || p == ST_UNKNOWN)
        return 0;
    return (r && !t && !p) || (!r && t && !p) || (!r && !t && p);
}

/* Сначала рассчитываем Q в рядах, затем объединяем оценки по времени. */
void analyze(Series data[], int k, float limit, Report *report)
{
    int c, i, t, state;
    Step *s;
    Point *row;
    Incident *event;

    report->size = report->count = report->errors = report->alarms = 0;
    for (t = 1; t <= MAX_POINTS; t++) {
        s = &report->steps[t];
        s->time = 0;
        s->alarm_q = 0;
        for (c = 0; c < COMP_COUNT; c++)
            s->state[c] = ST_UNKNOWN;
    }
    for (c = 0; c < COMP_COUNT; c++) {
        row = data[c].points;
        for (i = 0; i < data[c].size; i++) {
            t = row[i].time;
            s = &report->steps[t];
            s->time = t;
            if (t > report->size)
                report->size = t;
            row[i].q = i < k ? NAN : calc_q(row[i].x, row[i-k].x);
            state = check_state(row[i].q, limit);
            if (i >= k && state == ST_UNKNOWN)
                report->errors++;
            /* При повторах тревога имеет приоритет над нормой. */
            if (state > s->state[c])
                s->state[c] = state;
            if (state == ST_ALARM && fabsf(row[i].q) > fabsf(s->alarm_q))
                s->alarm_q = row[i].q;
        }
    }
    for (t = 1; t <= report->size; t++) {
        s = &report->steps[t];
        for (c = 0; c < COMP_COUNT; c++)
            if (s->state[c] == ST_ALARM)
                report->alarms++;
        if (check_incident(s->state)) {
            event = &report->incidents[report->count++];
            event->time = t;
            event->type = 1;
            event->count = 1;
            event->value = s->alarm_q;
        }
    }
}

