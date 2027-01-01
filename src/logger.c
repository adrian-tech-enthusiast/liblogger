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
 * @brief The calls that log a message: they look at what the program gives, and hand it to
 *   logger_delivery.c when somebody listens.
 */

#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <utf8.h>
#include "../include/logger.h"
#include "../include/logger_rule_exceptions.h"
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
 *   The text or the format. Nobody reads it here.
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

/** {@inheritdoc} */
void logger_error(const char *source, const char *text) {
  logger_log(LOGGER_ERROR, source, text);
}

/** {@inheritdoc} */
void logger_warning(const char *source, const char *text) {
  logger_log(LOGGER_WARNING, source, text);
}

/** {@inheritdoc} */
void logger_info(const char *source, const char *text) {
  logger_log(LOGGER_INFO, source, text);
}

/** {@inheritdoc} */
void logger_debug(const char *source, const char *text) {
  logger_log(LOGGER_DEBUG, source, text);
}

/** {@inheritdoc} */
void logger_log_text(enum logger_level level, const char *source, const char *format, ...) {
  if (!accept_call(level, source, format)) {
    return;
  }

  // The caller may still want to look at the error that it is logging.
  int error_number = errno;
  char text[LOGGER_LINE_SIZE];
  va_list values;
  va_start(values, format);
  int length = vsnprintf(text, sizeof(text), format, values);
  va_end(values);
  errno = error_number;

  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = (length >= LOGGER_LINE_SIZE)};

  // After a failure the text may have no end, so nobody reads it.
  if (length < 0) {
    message.text = "(this message could not be written)";
  }
  logger_internal_deliver_message(&message);
}

/** {@inheritdoc} */
void logger_log_file(enum logger_level level, const char *source, const char *text, const char *path, const char *reason) {
  const char *needed_text = (path == NULL) ? NULL : text;
  if (!accept_call(level, source, needed_text)) {
    return;
  }
  const char *shown_path = utf8_find_end(path, LOGGER_PATH_LENGTH);
  size_t reason_length = (reason == NULL) ? 0 : strlen(reason);
  if (reason_length == 0) {
    logger_log_text(level, source, "%s '%s'.", text, shown_path);
    return;
  }

  // The sentence of a status has its full stop already, and strerror() gives none.
  const char *full_stop = (reason[reason_length - 1] == '.') ? "" : ".";
  logger_log_text(level, source, "%s '%s': %s%s", text, shown_path, reason, full_stop);
}
