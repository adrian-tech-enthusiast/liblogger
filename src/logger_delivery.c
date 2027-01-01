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
 * @file logger_delivery.c
 * @brief The way of a message to each destination that takes its level, and the count of the
 *   messages that got lost on it. logger.c calls it for each message that somebody wants.
 */

#ifdef __STDC_NO_ATOMICS__
#error "liblogger needs a compiler that has the atomics of C11, <stdatomic.h>."
#endif

#include <errno.h>
#include <stdatomic.h>
#include <stdbool.h>
#include "logger_delivery.h"
#include "logger_destinations.h"

/**
 * The messages that got lost, on all threads.
 */
static atomic_size_t lost_count = 0;

/** {@inheritdoc} */
void logger_internal_count_lost_message(void) {
  atomic_fetch_add(&lost_count, 1);
}

/**
 * Hand a message to one destination, and count it when it gets lost there.
 *
 * @param const struct logger_destination *destination
 *   The destination.
 * @param const struct logger_message *message
 *   The message.
 */
static void deliver_to_destination(const struct logger_destination *destination, const struct logger_message *message) {
  bool has_arrived = destination->write_message(message, destination->context);
  if (!has_arrived) {
    logger_internal_count_lost_message();
  }
}

/** {@inheritdoc} */
void logger_internal_deliver_message(const struct logger_message *message) {
  // The caller may still want to look at the error that it is logging.
  int error_number = errno;

  // A destination that logs would call itself without end.
  bool has_entered = logger_internal_enter_delivery();
  if (!has_entered) {
    logger_internal_count_lost_message();
    return;
  }
  size_t place = 0;
  const struct logger_destination *destination = logger_internal_next_destination(message->level, &place);
  while (destination != NULL) {
    deliver_to_destination(destination, message);
    destination = logger_internal_next_destination(message->level, &place);
  }
  logger_internal_leave_delivery();
  errno = error_number;
}

/** {@inheritdoc} */
size_t logger_lost_count(void) {
  return atomic_load(&lost_count);
}
