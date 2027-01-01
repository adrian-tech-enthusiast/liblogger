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
 * @file recorder_unit_tests.h
 * @brief The tests of the recorder that keeps messages for a test.
 */

#ifndef RECORDER_UNIT_TESTS_H
#define RECORDER_UNIT_TESTS_H

#include <stddef.h>

/**
 * Test what a recorder keeps, and that it never looks silent when it isn't.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_recorder_unit_tests(void);

#endif // RECORDER_UNIT_TESTS_H
