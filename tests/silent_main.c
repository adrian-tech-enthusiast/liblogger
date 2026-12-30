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
 * @file silent_main.c
 * @brief Logs without a destination, and prints nothing.
 */

#include <stdio.h>
#include <stdlib.h>
#include "../include/logger.h"

/**
 * Log without a destination, in a program of its own: neither stdout nor stderr
 * may get anything but the last line. Both end up in the same output here.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when stderr can't be moved.
 */
int main(void) {
  const FILE *errors = freopen("/dev/stdout", "a", stderr);
  if (errors == NULL) {
    return EXIT_FAILURE;
  }
  for (int level = LOGGER_EMERGENCY; level <= LOGGER_DEBUG; level++) {
    logger_log((enum logger_level)level, "tests", "a text that nobody wants");
  }
  logger_log(LOGGER_EMERGENCY, "tests", NULL);
  size_t lost_count = logger_lost_count();
  printf("%zu message is lost, the one without a text.\n", lost_count);
  return EXIT_SUCCESS;
}
