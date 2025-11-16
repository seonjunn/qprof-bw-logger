# qprof-bw-logger

Qualcomm Profiler wrapper for monitoring DDR bandwidth metrics on Android devices.

## Features

- Captures DDR bandwidth for APPS0 (4661, CPU LITTLE cluster), APPS1 (4662, CPU BIG cluster), GPU (4663)
- Timestamped CSV output with dynamic labels from `/data/local/tmp/label`
- Optional stdout echo (`--stdout`)

## Requirements

- Android NDK (`ANDROID_NDK_HOME` set)
- Qualcomm Profiler SDK on device (run `/opt/qcom/Shared/QualcommProfiler/API/target-la/InstallerLA`)

## Usage

Build and deploy:
```bash
bash scripts/prepare.sh
```

Run profiling:
```bash
bash scripts/run.sh [--stdout]
```

Update labels during profiling:
```bash
adb shell 'echo -n "kernel_name" > /data/local/tmp/label'
```

## CSV Output

Format: `label,4661,4662,4663` with rows per sample. (unit: MB/s)

Output: `/data/local/tmp/csv/qprof_YYYYMMDD_HHMMSS.csv`

Manage CSVs (via adb):
```bash
bash scripts/csv.sh pull-all
bash scripts/csv.sh pull-latest
bash scripts/csv.sh clean-device
```

## References

- Based on `QProfilerDdrApiTest.c` (SDK: `/opt/qcom/Shared/QualcommProfiler/API/sample-code/ddr-test/`)
- [Qualcomm Profiler Docs](https://docs.qualcomm.com/bundle/publicresource/topics/80-54323-2/metrics-and-capabilities.html)
