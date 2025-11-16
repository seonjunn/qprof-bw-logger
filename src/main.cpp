#include "qprof/Profiler.hpp"
#include <thread>
#include <chrono>
#include <cmath>
#include <iostream>
#include <fstream>
#include <ctime>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>

static std::string MakeTimestampedCsvPath() {
  // Directory to collect CSV files
  const char* dir = "csv";
  // Ensure directory exists
  mkdir(dir, 0777);

  std::time_t t = std::time(nullptr);
  std::tm tm;
#if defined(_WIN32)
  localtime_s(&tm, &t);
#else
  localtime_r(&t, &tm);
#endif
  char buf[64];
  std::strftime(buf, sizeof(buf), "qprof_%Y%m%d_%H%M%S.csv", &tm);
  std::string path = std::string(dir) + "/" + buf;
  return path;
}

int main(int argc, char** argv) {
  qprof::Profiler& profiler = qprof::Profiler::Get();

  // Parse args for optional stdout echo
  bool echo_stdout = false;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--stdout" || arg == "-p") {
      echo_stdout = true;
    }
  }
  profiler.SetEchoStdout(echo_stdout);

  // Create directory and open timestamped CSV file (overwrite new file)
  std::string csv_path = MakeTimestampedCsvPath();
  std::ofstream csv(csv_path.c_str(), std::ios::out | std::ios::trunc);
  profiler.SetFile(csv);

  profiler.Start();

  std::this_thread::sleep_for(std::chrono::milliseconds(1000*1000));

  profiler.Stop();
  
  return 0;
}
