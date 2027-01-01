/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file main.c
 * @brief The test program: it runs every group of tests.
 */

#include <stddef.h>
#include <test.h>
#include "destination_unit_tests.h"
#include "line_unit_tests.h"
#include "log_unit_tests.h"
#include "recorder_unit_tests.h"
#include "status_unit_tests.h"
#include "stream_unit_tests.h"
#include "thread_unit_tests.h"

/**
 * Run every group of tests.
 *
 * @return int
 *   EXIT_SUCCESS when all of them passed; otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"a message on its way", run_log_unit_tests, NULL},
    {"the destinations", run_destination_unit_tests, NULL},
    {"a line", run_line_unit_tests, NULL},
    {"a stream", run_stream_unit_tests, NULL},
    {"the recorder", run_recorder_unit_tests, NULL},
    {"several threads", run_thread_unit_tests, NULL},
    {"the statuses", run_status_unit_tests, NULL},
  };

  // The library allocates nothing, so there are no blocks to count.
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
