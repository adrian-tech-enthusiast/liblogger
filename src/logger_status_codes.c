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
 * @file logger_status_codes.c
 * @brief The sentences for the answers of the library.
 */

#include "../include/logger_status_codes.h"

/** {@inheritdoc} */
const char* logger_status_text(enum logger_status status) {
  switch (status) {
    case LOGGER_OK:
      return "It worked.";
    case LOGGER_BAD_ARGUMENT:
      return "The call is wrong: something is missing, or the level is unknown.";
    case LOGGER_NO_ROOM:
      return "There are as many destinations as the logger can have.";
    case LOGGER_ADDED_ALREADY:
      return "It was added before, and is there still.";
    case LOGGER_NOT_ADDED:
      return "It can't be removed, because it isn't there.";
    case LOGGER_INSIDE_A_MESSAGE:
      return "The function of a destination can't add or remove anything while it takes a message.";
    default:
      return "This number is no status of liblogger.";
  }
}
