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
 * @file status_unit_tests.c
 * @brief The tests of the sentences for the answers of the library.
 */

#include <stdlib.h>
#include <test.h>
#include "../include/logger_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status, and its sentence.
 */
struct status_case {

  /**
   * What is checked.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum logger_status status.
   */
  enum logger_status status;

  /**
   * The sentence.
   *
   * @var const char *text.
   */
  const char *text;
};

/** {@inheritdoc} */
int run_status_unit_tests(void) {
  static const struct status_case cases[] = {
    {"the sentence of LOGGER_OK", LOGGER_OK, "It worked."},
    {"the sentence of LOGGER_BAD_ARGUMENT", LOGGER_BAD_ARGUMENT, "The call is wrong: something is missing, or the level is unknown."},
    {"the sentence of LOGGER_NO_ROOM", LOGGER_NO_ROOM, "There are as many destinations as the logger can have."},
    {"the sentence of LOGGER_ADDED_ALREADY", LOGGER_ADDED_ALREADY, "It was added before, and is there still."},
    {"the sentence of LOGGER_NOT_ADDED", LOGGER_NOT_ADDED, "It can't be removed, because it isn't there."},
    {"the sentence of LOGGER_INSIDE_A_MESSAGE", LOGGER_INSIDE_A_MESSAGE, "The function of a destination can't add or remove anything while it takes a message."},
    {"the sentence of a number below the first status", (enum logger_status)-1, "This number is no status of liblogger."},
    {"the sentence of a number behind the last status", (enum logger_status)(LOGGER_INSIDE_A_MESSAGE + 1), "This number is no status of liblogger."},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const char *text = logger_status_text(cases[i].status);
    failure_count += unit_test_text(cases[i].name, text, cases[i].text);
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
