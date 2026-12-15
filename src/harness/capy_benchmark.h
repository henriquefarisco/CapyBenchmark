#ifndef CAPY_BENCHMARK_H
#define CAPY_BENCHMARK_H

#include <stddef.h>
#include <stdint.h>

#define CAPY_BENCHMARK_NAME_MAX 64u
#define CAPY_BENCHMARK_VERSION_MAX 32u
#define CAPY_BENCHMARK_PLATFORM_MAX 64u
#define CAPY_BENCHMARK_REASON_MAX 128u
#define CAPY_BENCHMARK_SERIAL_MAX 1024u
#define CAPY_BENCHMARK_MAX_SAMPLES 256u

enum capy_benchmark_result_code {
  CAPY_BENCHMARK_PASS = 0,
  CAPY_BENCHMARK_FAIL_REGRESSION,
  CAPY_BENCHMARK_FAIL_INVALID_REPORT,
  CAPY_BENCHMARK_FAIL_UNSUPPORTED
};

/* Bit flags for capy_benchmark_failing_metrics(): one per bounded metric,
 * OR-combined. */
enum capy_benchmark_metric_flag {
  CAPY_BENCHMARK_METRIC_AVERAGE_FPS = 1 << 0,
  CAPY_BENCHMARK_METRIC_P95_FRAME_TIME = 1 << 1,
  CAPY_BENCHMARK_METRIC_P99_FRAME_TIME = 1 << 2,
  CAPY_BENCHMARK_METRIC_INPUT_LATENCY = 1 << 3,
  CAPY_BENCHMARK_METRIC_CPU_USAGE = 1 << 4,
  CAPY_BENCHMARK_METRIC_MEMORY_PEAK = 1 << 5,
  CAPY_BENCHMARK_METRIC_DROPPED_EVENTS = 1 << 6,
  CAPY_BENCHMARK_METRIC_STATE_CHECKSUM = 1 << 7,
  CAPY_BENCHMARK_METRIC_INVALID_REPORT = 1 << 8
};

struct capy_benchmark_metrics {
  uint32_t average_fps_milli;
  uint32_t p95_frame_time_us;
  uint32_t p99_frame_time_us;
  uint32_t input_latency_us;
  uint32_t cpu_usage_milli;
  uint32_t memory_peak_kib;
  uint32_t dropped_events;
  uint32_t state_checksum;
};

struct capy_benchmark_report {
  char name[CAPY_BENCHMARK_NAME_MAX];
  char benchmark_version[CAPY_BENCHMARK_VERSION_MAX];
  char runner_version[CAPY_BENCHMARK_VERSION_MAX];
  char platform[CAPY_BENCHMARK_PLATFORM_MAX];
  uint32_t replay_id;
  uint32_t seed;
  struct capy_benchmark_metrics metrics;
};

struct capy_benchmark_thresholds {
  uint32_t min_average_fps_milli;
  uint32_t max_p95_frame_time_us;
  uint32_t max_p99_frame_time_us;
  uint32_t max_input_latency_us;
  uint32_t max_cpu_usage_milli;
  uint32_t max_memory_peak_kib;
  uint32_t max_dropped_events;
  uint32_t expected_state_checksum;
  uint32_t require_state_checksum;
};

struct capy_benchmark_evaluation {
  enum capy_benchmark_result_code code;
  char reason[CAPY_BENCHMARK_REASON_MAX];
};

struct capy_benchmark_replay {
  uint32_t replay_id;
  uint32_t seed;
  uint32_t frame_budget;
};

struct capy_benchmark_collector {
  uint32_t frame_times_us[CAPY_BENCHMARK_MAX_SAMPLES];
  uint32_t count;
  uint32_t max_input_latency_us;
  uint32_t dropped_events;
  uint32_t memory_peak_kib;
  uint32_t cpu_usage_milli;
  uint32_t last_state_checksum;
  uint64_t total_frame_us;
};

void capy_benchmark_report_init(struct capy_benchmark_report *report,
                                const char *name,
                                const char *benchmark_version,
                                const char *runner_version,
                                const char *platform);
int capy_benchmark_report_valid(const struct capy_benchmark_report *report);
void capy_benchmark_evaluate(const struct capy_benchmark_report *report,
                             const struct capy_benchmark_thresholds *thresholds,
                             struct capy_benchmark_evaluation *out);
/* All-violations query: returns a bitmask (CAPY_BENCHMARK_METRIC_*) of every
 * threshold the report breaches at once, complementing the first-failure
 * verdict of capy_benchmark_evaluate. Returns 0 when within all thresholds
 * and CAPY_BENCHMARK_METRIC_INVALID_REPORT for a NULL/invalid report or NULL
 * thresholds. Pure and deterministic. */
uint32_t capy_benchmark_failing_metrics(
    const struct capy_benchmark_report *report,
    const struct capy_benchmark_thresholds *thresholds);

/* Derive regression thresholds from a known-good baseline report and a
 * tolerance in parts-per-1000 (0..1000 = 0%..100%): the fps metric gets a
 * floor `tolerance` below the baseline, the other metrics get ceilings
 * `tolerance` above it, and the state checksum is pinned exactly. Returns 0
 * (zeroing `out`) for a NULL/invalid baseline or a tolerance above 1000. */
int capy_benchmark_thresholds_from_baseline(
    const struct capy_benchmark_report *baseline, uint32_t tolerance_milli,
    struct capy_benchmark_thresholds *out);
/* Serialize a threshold set to the line-oriented `key=value` form (the 9
 * fields in declaration order, then the `---` sentinel) so a regression gate
 * can be persisted/version-controlled directly. Pure; returns the byte count
 * or 0 (emptying `out`) on a NULL output / too-small buffer. */
int capy_benchmark_thresholds_serialize(
    const struct capy_benchmark_thresholds *thresholds, char *out,
    size_t out_size);
int capy_benchmark_thresholds_parse(const char *text, size_t len,
                                    struct capy_benchmark_thresholds *out);
int capy_benchmark_report_serialize(const struct capy_benchmark_report *report,
                                    char *out, size_t out_size);
int capy_benchmark_evaluation_serialize(
    const struct capy_benchmark_evaluation *eval, char *out, size_t out_size);
int capy_benchmark_replay_valid(const struct capy_benchmark_replay *replay);
int capy_benchmark_replay_serialize(const struct capy_benchmark_replay *replay,
                                    char *out, size_t out_size);
int capy_benchmark_replay_parse(const char *text, size_t len,
                                struct capy_benchmark_replay *out);
int capy_benchmark_report_parse(const char *text, size_t len,
                                struct capy_benchmark_report *out);
int capy_benchmark_evaluation_parse(const char *text, size_t len,
                                    struct capy_benchmark_evaluation *out);

void capy_benchmark_collector_init(struct capy_benchmark_collector *c);
int capy_benchmark_collector_push(struct capy_benchmark_collector *c,
                                  uint32_t frame_time_us,
                                  uint32_t input_latency_us,
                                  uint32_t state_checksum);
int capy_benchmark_collector_finalize(
    const struct capy_benchmark_collector *c,
    struct capy_benchmark_metrics *out);

#endif
