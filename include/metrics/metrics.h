#ifndef MYFRAME_METRICS_H
#define MYFRAME_METRICS_H
typedef struct MetricsSnapshot {
    double cpu_usage_percent;
    double ram_used_gb;
    double ram_total_gb;
    int cpu_usage_available;
    int ram_available;
} MetricsSnapshot;
void metrics_initialize(void);
void metrics_update(MetricsSnapshot *snapshot);
#endif
