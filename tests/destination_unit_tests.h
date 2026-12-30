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
 * @file destination_unit_tests.h
 * @brief The tests of the destinations.
 */

#ifndef DESTINATION_UNIT_TESTS_H
#define DESTINATION_UNIT_TESTS_H

/**
 * Test how destinations are added and removed, and what happens when one of them
 * fails or logs something itself.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_destination_unit_tests(void);

#endif // DESTINATION_UNIT_TESTS_H
