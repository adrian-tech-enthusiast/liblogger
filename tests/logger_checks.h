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
 * @file logger_checks.h
 * @brief What several groups of tests ask the library: whether a destination or a stream is added
 *   or removed, and how many messages get lost.
 */

#ifndef LOGGER_CHECKS_H
#define LOGGER_CHECKS_H

#include <stddef.h>
#include <stdio.h>
#include "../include/logger.h"
#include "../include/logger_status_codes.h"

/**
 * Check what logger_add_destination() gives.
 *
 * @param const struct logger_destination *destination
 *   The destination, or NULL.
 * @param enum logger_status expected_status
 *   What it has to be.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   0 when it is the expected status; otherwise 1.
 */
size_t check_add(const struct logger_destination *destination, enum logger_status expected_status, const char *name);

/**
 * Check what logger_remove_destination() gives.
 *
 * @param const struct logger_destination *destination
 *   The destination, or NULL.
 * @param enum logger_status expected_status
 *   What it has to be.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   0 when it is the expected status; otherwise 1.
 */
size_t check_remove(const struct logger_destination *destination, enum logger_status expected_status, const char *name);

/**
 * Check what logger_add_stream() gives for the short form.
 *
 * @param FILE *stream
 *   The stream, or NULL.
 * @param enum logger_level lowest_level
 *   The least important level that it gets.
 * @param enum logger_status expected_status
 *   What it has to be.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   0 when it is the expected status; otherwise 1.
 */
size_t check_add_stream(FILE *stream, enum logger_level lowest_level, enum logger_status expected_status, const char *name);

/**
 * Check what logger_remove_stream() gives.
 *
 * @param const FILE *stream
 *   The stream, or NULL.
 * @param enum logger_status expected_status
 *   What it has to be.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   0 when it is the expected status; otherwise 1.
 */
size_t check_remove_stream(const FILE *stream, enum logger_status expected_status, const char *name);

/**
 * Log one message, and count how often it gets lost.
 *
 * @param enum logger_level level
 *   Its level.
 *
 * @return size_t
 *   What logger_lost_count() gives more than before.
 */
size_t count_lost(enum logger_level level);

#endif // LOGGER_CHECKS_H
