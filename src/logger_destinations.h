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
 * @file logger_destinations.h
 * @brief What the other files ask the list of destinations: logger.c whether a level is one of
 *   the eight, logger_delivery.c who takes it, logger_stream.c whether the list can change now,
 *   and logger_recorder.c whether its own destination is there.
 */

#ifndef LOGGER_DESTINATIONS_H
#define LOGGER_DESTINATIONS_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/logger.h"

/**
 * Tell whether a level is one of the eight.
 *
 * @param enum logger_level level
 *   The level.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
bool logger_internal_is_level(enum logger_level level);

/**
 * Give the next destination that takes a level, in the order in which they were added.
 *
 * @param enum logger_level level
 *   The level, one of the eight.
 * @param size_t *place
 *   Where to go on in the list: 0 for the first call. It moves behind the destination.
 *
 * @return const struct logger_destination*
 *   The destination, or NULL when there is no other one.
 */
const struct logger_destination* logger_internal_next_destination(enum logger_level level, size_t *place);

/**
 * Tell whether this thread hands a message to the destinations.
 *
 * @return bool
 *   true from logger_internal_enter_delivery() to logger_internal_leave_delivery(); otherwise
 *   false.
 */
bool logger_internal_is_delivering(void);

/**
 * Mark that this thread hands a message to the destinations. Until
 * logger_internal_leave_delivery(), a destination that it calls can't add or remove one: the
 * next one would miss the message. The mark says nothing to other threads.
 *
 * @return bool
 *   true when the delivery can begin. false when this thread is inside of one already, because a
 *   destination logs a message itself.
 */
bool logger_internal_enter_delivery(void);

/**
 * Take the mark of logger_internal_enter_delivery() away.
 */
void logger_internal_leave_delivery(void);

/**
 * Tell whether a destination is in the list.
 *
 * @param const struct logger_destination *destination
 *   The destination. Only its address is compared, so nothing of it is read.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
bool logger_internal_has_destination(const struct logger_destination *destination);

#endif // LOGGER_DESTINATIONS_H
