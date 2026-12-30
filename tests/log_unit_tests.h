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
 * @file log_unit_tests.h
 * @brief The tests of a message on its way.
 */

#ifndef LOG_UNIT_TESTS_H
#define LOG_UNIT_TESTS_H

/**
 * Test what logger_log() sends, and what it counts as lost.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_log_unit_tests(void);

#endif // LOG_UNIT_TESTS_H
