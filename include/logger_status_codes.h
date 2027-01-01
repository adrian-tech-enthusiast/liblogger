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
 * @file logger_status_codes.h
 * @brief Everything that a call can answer, and a sentence for each answer.
 */

#ifndef LOGGER_STATUS_CODES_H
#define LOGGER_STATUS_CODES_H

/**
 * How a call ended.
 */
enum logger_status {

  /**
   * It worked.
   */
  LOGGER_OK = 0,

  /**
   * The call is wrong: a pointer is NULL, or a destination has no function or an unknown level.
   */
  LOGGER_BAD_ARGUMENT = 1,

  /**
   * There are LOGGER_DESTINATION_LIMIT destinations already.
   */
  LOGGER_NO_ROOM = 2,

  /**
   * It was added before, and is there still.
   */
  LOGGER_ADDED_ALREADY = 3,

  /**
   * It can't be removed, because it isn't there.
   */
  LOGGER_NOT_ADDED = 4,

  /**
   * The call comes from the function of a destination, while that one takes a message. Nothing can
   * be added or removed there: the next destination would miss the message.
   */
  LOGGER_INSIDE_A_MESSAGE = 5,
};

/**
 * Give the sentence for a status, for a message of the program.
 *
 * @param enum logger_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that
 *   is no status has a sentence too, so the answer is never NULL.
 */
const char* logger_status_text(enum logger_status status);

#endif // LOGGER_STATUS_CODES_H
