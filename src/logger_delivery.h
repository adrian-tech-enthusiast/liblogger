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
 * @file logger_delivery.h
 * @brief What logger.c calls to deliver a message, and to count one that got lost.
 */

#ifndef LOGGER_DELIVERY_H
#define LOGGER_DELIVERY_H

#include "../include/logger.h"

/**
 * Count a message that got lost.
 */
void logger_internal_count_lost_message(void);

/**
 * Hand a message to each destination that takes its level. When a destination loses it,
 * that counts as a lost message, and so does a message that a destination logs itself.
 * errno stays as it is.
 *
 * @param const struct logger_message *message
 *   The message. Its level is one of the eight, and its source and its text aren't NULL.
 */
void logger_internal_deliver_message(const struct logger_message *message);

#endif // LOGGER_DELIVERY_H
