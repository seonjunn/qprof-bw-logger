#include "qprof/Profiler.hpp"

#include <cstring>
#include <cstdio>
#include <iostream>
#include <fstream>
#include <mutex>
#include <unordered_map>
#include <string>
#include <limits>
#include <cmath>

#define PROFILER_CONFIG_MAX_LENGTH 1024

namespace qprof {

// CSV state and guards for callback thread-safety
static std::mutex csv_mutex_;
static bool csv_header_written_ = false;
static uint32_t count_ = 0;

// Metric IDs to capture (apps small, apps big, gpu)
static const uint32_t kMetricAppsSmall = 4661;
static const uint32_t kMetricAppsBig   = 4662;
static const uint32_t kMetricGpu       = 4663;

// Read label from the Android device path; fallback to "idle" on error
static std::string ReadLabel() {
  const char* path = "/data/local/tmp/label";
  std::ifstream in(path);
  if (!in.is_open()) {
    return std::string("idle");
  }
  std::string content;
  std::getline(in, content, '\0'); // read all
  // trim trailing newlines and spaces
  while (!content.empty() && (content.back() == '\n' || content.back() == '\r' || content.back() == ' ' || content.back() == '\t')) {
    content.pop_back();
  }
  if (content.empty()) {
    content = "idle";
  }
  return content;
}

Profiler::Profiler(void (*result_callback)(LpProfilingResult), void (*message_callback)(LpProfilingMessage)) {
  context_request_ = new ContextRequest();
  auto status = qp_initialize(context_request_, nullptr);
  if (status != RETURN_CODE_SUCCESS) {
    fprintf(stderr, "Failed to initialize QProfiler API: %d\n", static_cast<int>(status));
    abort();
  }

  auto capability_name = "profiler:apps-proc-ddr-metrics";

  start_config_ = new ProfilingEventStartConfiguration();
  start_config_->capabilityName.capabilityNameLen = snprintf((char*)start_config_->capabilityName.capabilityName,
                                                             CAPABILITY_NAME_LENGTH, "%s", capability_name);
  // Capture all three metrics as separate columns in CSV
  start_config_->metricIds.metricIdsLen = 3;
  start_config_->metricIds.metricIds[0] = kMetricAppsSmall;  // APPS0: CPU small cluster bandwidth (MBps)
  start_config_->metricIds.metricIds[1] = kMetricAppsBig;    // APPS1: CPU big cluster bandwidth (MBps)
  start_config_->metricIds.metricIds[2] = kMetricGpu;        // GPU bandwidth (MBps)

  start_config_->streamingRate = 200;
  start_config_->samplingRate = 10;

  start_config_->resultType = RESULT_TYPE_GENERIC_STRUCT;
  start_config_->profilerConfig = nullptr;

  stop_config_ = new ProfilingEventStopConfiguration();
  stop_config_->capabilityName.capabilityNameLen = snprintf((char*)stop_config_->capabilityName.capabilityName,
                                                            CAPABILITY_NAME_LENGTH, "%s", capability_name);
  stop_config_->metricIds.metricIdsLen = 0;

  qp_setResultCallback(context_request_, result_callback);
  qp_setMessageCallback(context_request_, message_callback);
}

Profiler::~Profiler() {
  if (start_config_ != nullptr) {
    delete start_config_;
  }

  if (stop_config_ != nullptr) {
    delete stop_config_;
  }

  if (qp_destroy(context_request_) != RETURN_CODE_SUCCESS) {
    fprintf(stderr, "Failed to destroy QProfiler API context\n");
    abort();
  }

  if (context_request_ != nullptr) {
    delete context_request_;
  }

  fprintf(stdout, "Completed %u profiling iterations\n", count_);
}

void Profiler::Start() {
  auto status = qp_start(context_request_, start_config_);
  if (status != RETURN_CODE_SUCCESS) {
    fprintf(stderr, "Failed to start QProfiler API: %d\n", static_cast<int>(status));
    abort();
  }
}

void Profiler::Stop() {
  auto status = qp_stop(context_request_, stop_config_);
  if (status != RETURN_CODE_SUCCESS) {
    fprintf(stderr, "Failed to stop QProfiler API: %d\n", static_cast<int>(status));
    abort();
  }
  count_++;
}

void Profiler::ResultCallback(LpProfilingResult profiling_result) {
  if (profiling_result == nullptr) {
    return;
  }

  // Build a snapshot of metric values for this callback tick
  double apps_small = std::numeric_limits<double>::quiet_NaN();
  double apps_big = std::numeric_limits<double>::quiet_NaN();
  double gpu = std::numeric_limits<double>::quiet_NaN();

  for (uint32_t i = 0; i < profiling_result->profilingResultGeneric->metricResponseLen; i++) {
    uint32_t metric_id = profiling_result->profilingResultGeneric->metricResponse[i].metricId;
    double value = profiling_result->profilingResultGeneric->metricResponse[i].value.doubleValue;

    if (metric_id == kMetricAppsSmall) {
      apps_small = value;
    } else if (metric_id == kMetricAppsBig) {
      apps_big = value;
    } else if (metric_id == kMetricGpu) {
      gpu = value;
    }
  }

  // Write CSV row: label,4661,4662,4663
  auto& instance = Profiler::Get();
  if (instance.file_ != nullptr) {
    std::lock_guard<std::mutex> lock(csv_mutex_);

    if (!csv_header_written_) {
      // Header once
      *instance.file_ << "label,4661,4662,4663" << std::endl;
      csv_header_written_ = true;
    }

    std::string label = ReadLabel();

    auto write_val = [&](double v) {
      if (std::isnan(v)) {
        *instance.file_ << "";  // empty for missing
      } else {
        *instance.file_ << v;
      }
    };

    *instance.file_ << label << ",";
    write_val(apps_small);
    *instance.file_ << ",";
    write_val(apps_big);
    *instance.file_ << ",";
    write_val(gpu);
    *instance.file_ << std::endl;
    instance.file_->flush();

    if (instance.echo_stdout_) {
      // Mirror the same CSV row to stdout
      std::cout << label << ",";
      if (std::isnan(apps_small)) std::cout << ""; else std::cout << apps_small;
      std::cout << ",";
      if (std::isnan(apps_big)) std::cout << ""; else std::cout << apps_big;
      std::cout << ",";
      if (std::isnan(gpu)) std::cout << ""; else std::cout << gpu;
      std::cout << std::endl;
    }
  }

  if (qp_freeProfilingResult(profiling_result) != RETURN_CODE_SUCCESS) {
    fprintf(stderr, "Failed to free profiling result");
    abort();
  }
}

void Profiler::MessageCallback(LpProfilingMessage profiling_message) {
  if (profiling_message == nullptr) {
    return;
  }

  std::cout << "Profiling Message: " << std::endl;
  std::cout << profiling_message->message << std::endl;
}

}  // namespace qprof
