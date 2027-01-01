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
 * @file logger_rule_exceptions.h
 * @brief The one function of the library that breaks two rules of its code on purpose.
 *
 * - It takes any number of values, with "...". C looks at neither their number nor their types.
 * - It has an attribute, which isn't C11. gcc and clang know it, and compare each value with the
 *   format then: a wrong one is a warning of the compiler.
 *
 * The attribute makes the first exception safe. Without the two, a message with a number needs an
 * array, its size, snprintf() and the length that it returned, and each of them can be a wrong one.
 *
 * No other function of the library may do this, and none stands here but this one. A program for a
 * compiler that doesn't know the attribute leaves this header out. All of logger.h is C11.
 */

#ifndef LOGGER_RULE_EXCEPTIONS_H
#define LOGGER_RULE_EXCEPTIONS_H

#include "logger.h"

/**
 * Send a message with numbers or other values in it, as printf() writes them:
 *
 *   logger_log_text(LOGGER_WARNING, "calibrate", "only %d of %d runs finished.", 180, 200);
 *
 * - When nobody takes the level, nothing is formatted. So a loop needs no logger_is_on() for it.
 * - A text of LOGGER_LINE_SIZE bytes or more is cut, and the message says so.
 * - A value that printf() can't write, such as a wide character that the language doesn't have,
 *   gives the text "(this message could not be written)".
 *
 * A text that comes from outside is never the format, because it can hold a "%". Take logger_log()
 * or logger_error() for it, or the format "%s".
 *
 * It sends nothing in the same cases as logger_log(), and errno stays as it was.
 *
 * @param enum logger_level level
 *   How important the message is.
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *format
 *   The text, with a place for each value, as printf() takes it.
 * @param ...
 *   The values.
 */
__attribute__((format(printf, 3, 4))) void logger_log_text(enum logger_level level, const char *source, const char *format, ...);

#endif // LOGGER_RULE_EXCEPTIONS_H
