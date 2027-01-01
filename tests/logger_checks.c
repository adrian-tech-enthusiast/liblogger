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
 * @file logger_checks.c
 * @brief What several groups of tests ask the library: whether a destination or a stream is added
 *   or removed, and how many messages get lost.
 */

#include <stdio.h>
#include <test.h>
#include "logger_checks.h"

/** {@inheritdoc} */
size_t check_add(const struct logger_destination *destination, enum logger_status expected_status, const char *name) {
  enum logger_status status = logger_add_destination(destination);
  return unit_test_report("logger_add_destination()", name, status == expected_status);
}

/** {@inheritdoc} */
size_t check_remove(const struct logger_destination *destination, enum logger_status expected_status, const char *name) {
  enum logger_status status = logger_remove_destination(destination);
  return unit_test_report("logger_remove_destination()", name, status == expected_status);
}

/** {@inheritdoc} */
size_t check_add_stream(FILE *stream, enum logger_level lowest_level, enum logger_status expected_status, const char *name) {
  enum logger_status status = logger_add_stream(stream, lowest_level, LOGGER_SHORT);
  return unit_test_report("logger_add_stream()", name, status == expected_status);
}

/** {@inheritdoc} */
size_t check_remove_stream(const FILE *stream, enum logger_status expected_status, const char *name) {
  enum logger_status status = logger_remove_stream(stream);
  return unit_test_report("logger_remove_stream()", name, status == expected_status);
}

/** {@inheritdoc} */
size_t count_lost(enum logger_level level) {
  size_t lost_before = logger_lost_count();
  logger_log(level, "tests", "a text");
  return logger_lost_count() - lost_before;
}
