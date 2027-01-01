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
 * @file logger.c
 * @brief The two calls that log a message: they look at what the program gives, and hand it to
 *   logger_delivery.c when somebody listens.
 */

#include <stdbool.h>
#include <string.h>
#include "../include/logger.h"
#include "logger_delivery.h"
#include "logger_destinations.h"

/**
 * Look at a call, and at who listens. A wrong call counts as a lost message, whether anybody
 * listens or not.
 *
 * @param enum logger_level level
 *   How important the message is.
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text. Nobody reads it here.
 *
 * @return bool
 *   true when its message has to go to somebody. false when nobody takes the level, or when the
 *   call has an unknown level, no source or no text.
 */
static bool accept_call(enum logger_level level, const char *source, const char *text) {
  if (!logger_internal_is_level(level) || source == NULL || text == NULL) {
    logger_internal_count_lost_message();
    return false;
  }
  return logger_is_on(level);
}

/** {@inheritdoc} */
void logger_log(enum logger_level level, const char *source, const char *text) {
  if (!accept_call(level, source, text)) {
    return;
  }
  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = false};
  logger_internal_deliver_message(&message);
}

/**
 * Look at a text and at the number that came with it. The text is cut off when it is shorter, and
 * other words take its place when it can't be what snprintf() wrote.
 *
 * @param struct logger_message *message
 *   The message, with its text.
 * @param int length
 *   The number that snprintf() is said to have returned.
 */
static void compare_length(struct logger_message *message, int length) {
  // After a failed snprintf() the text may have no end, so nobody reads it.
  if (length < 0) {
    message->text = "(this message could not be written)";
    return;
  }

  size_t text_length = strlen(message->text);
  message->is_cut_off = (text_length < (size_t)length);
  if (text_length > (size_t)length) {
    message->text = "(this message is longer than its given length)";
  }
}

/** {@inheritdoc} */
void logger_log_formatted(enum logger_level level, const char *source, const char *text, int length) {
  if (!accept_call(level, source, text)) {
    return;
  }
  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = false};
  compare_length(&message, length);
  logger_internal_deliver_message(&message);
}
