// CHECK-based tests for TimeFormatter (format, formatWithMillis, formatSMPTE).

#include "TimeFormatter.h"
#include "check.h"

#include <QString>
#include <cmath>
#include <cstdio>
#include <limits>

int main() {
  // format()
  CHECK(TimeFormatter::format(-500) == "00:00");
  CHECK(TimeFormatter::format(0) == "00:00");
  CHECK(TimeFormatter::format(65000) == "01:05");
  CHECK(TimeFormatter::format(3661000) == "01:01:01");

  // formatWithMillis()
  CHECK(TimeFormatter::formatWithMillis(-1) == "00:00.000");
  CHECK(TimeFormatter::formatWithMillis(0) == "00:00.000");
  CHECK(TimeFormatter::formatWithMillis(65432) == "01:05.432");

  // formatSMPTE()
  CHECK(TimeFormatter::formatSMPTE(-100, 25.0) == "00:00:00:00");
  CHECK(TimeFormatter::formatSMPTE(0, 25.0) == "00:00:00:00");
  CHECK(TimeFormatter::formatSMPTE(500, 25.0) == "00:00:00:12");
  CHECK(TimeFormatter::formatSMPTE(999, 25.0) == "00:00:00:24");
  CHECK(TimeFormatter::formatSMPTE(1000, 25.0) == "00:00:01:00");
  CHECK(TimeFormatter::formatSMPTE(3661500, 24.0) == "01:01:01:12");
  CHECK(TimeFormatter::formatSMPTE(999, 29.97) == "00:00:00:29");
  // Invalid fps falls back to 25.0
  CHECK(TimeFormatter::formatSMPTE(500, 0.0) == "00:00:00:12");
  CHECK(TimeFormatter::formatSMPTE(500, -30.0) == "00:00:00:12");
  CHECK(TimeFormatter::formatSMPTE(500, std::numeric_limits<double>::quiet_NaN()) == "00:00:00:12");

  printf("test_timeformatter: OK\n");
  return 0;
}
