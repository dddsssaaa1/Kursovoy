#ifndef TELEMETRY_H
#define TELEMETRY_H

#define MAX_POINTS 100
#define LIMIT 2.0f
enum { RAM, TMP, PWR, COMP_COUNT };
enum { ST_UNKNOWN = -1, ST_NORM, ST_ALARM };

typedef struct {
    int time;
    int type;
    int count;
    float value;
} Incident;

typedef struct {
    int time;
    float x, q;
} Point;

typedef struct {
    Point points[MAX_POINTS];
    int size;
} Series;

typedef struct {
    int time;
    int state[COMP_COUNT];
    float alarm_q;
} Step;

typedef struct {
    Step steps[MAX_POINTS + 1];
    Incident incidents[MAX_POINTS];
    int size, count, errors, alarms;
} Report;

typedef struct {
    int n;
    double mean, min, max, range, cv;
} Stats;

/* Источники измерений */
void load_test(Series data[]);
int read_telemetry(const char *path, Series data[]);
int read_manual(Series data[]);
int read_line(char line[], int capacity);

/* Расчёт и проверка состояний */
float calc_q(float current, float previous);
int check_state(float q, float limit);
int check_incident(const int state[]);
void analyze(Series data[], int k, float limit, Report *report);
Stats calc_stats(const Series *series, int use_q, int first, int last);

/* Вывод результатов */
void print_statistics(const Series data[], int n);
void print_incidents(const Report *report);
int print_telemetry(const Series data[]);
void print_report(const Series data[], int k, float limit, const Report *report);
#endif
