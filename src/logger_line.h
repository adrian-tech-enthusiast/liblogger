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
 * @file logger_line.h
 * @brief What logger_stream.c and logger_recorder.c call to write a message as one line of
 *   text.
 */

#ifndef LOGGER_LINE_H
#define LOGGER_LINE_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/logger.h"

/**
 * A line.
 */
struct logger_line {

  /**
   * Its letters, without a zero at the end.
   *
   * @var char text[LOGGER_LINE_SIZE].
   */
  char text[LOGGER_LINE_SIZE];

  /**
   * How many bytes they have.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * true when a part of the message is missing; otherwise false.
   *
   * @var bool is_cut_off.
   */
  bool is_cut_off;
};

/**
 * Write a message into a line, with its line feed.
 *
 * @param struct logger_line *line_out
 *   Receives the line. What was in it is gone.
 * @param const struct logger_message *message
 *   The message.
 * @param enum logger_form form
 *   What the line looks like.
 * @param bool has_time
 *   true for a line that has the time in the long form, when there is one; false for a line that
 *   never has it.
 */
void logger_internal_build_line(struct logger_line *line_out, const struct logger_message *message, enum logger_form form, bool has_time);

/**
 * Tell whether a form is one of the two.
 *
 * @param enum logger_form form
 *   The form.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
bool logger_internal_is_form(enum logger_form form);

#endif // LOGGER_LINE_H
