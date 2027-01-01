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
 * @file logger_destinations.c
 * @brief The list of destinations: who listens, and from which level on. The program adds and
 *   removes them, and logger_delivery.c goes through them with each message.
 */

#include <stdbool.h>
#include "../include/logger_status_codes.h"
#include "logger_destinations.h"

/**
 * The destinations, in the order in which they were added. They have no lock: the program
 * changes them while no other thread logs.
 */
static const struct logger_destination *destinations[LOGGER_DESTINATION_LIMIT] = {NULL};

/**
 * How many of them there are.
 */
static size_t destination_count = 0;

/**
 * true while this thread hands a message to the destinations.
 */
static _Thread_local bool is_delivering = false;

/** {@inheritdoc} */
bool logger_internal_is_level(enum logger_level level) {
  int number = (int)level;
  return number >= LOGGER_EMERGENCY && number <= LOGGER_DEBUG;
}

/**
 * Tell whether a destination takes the messages of a level.
 *
 * @param const struct logger_destination *destination
 *   The destination.
 * @param enum logger_level level
 *   The level, one of the eight.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool destination_takes_level(const struct logger_destination *destination, enum logger_level level) {
  return level <= destination->lowest_level;
}

/** {@inheritdoc} */
const struct logger_destination* logger_internal_next_destination(enum logger_level level, size_t *place) {
  while (*place < destination_count) {
    const struct logger_destination *destination = destinations[*place];
    (*place)++;
    if (destination_takes_level(destination, level)) {
      return destination;
    }
  }
  return NULL;
}

/** {@inheritdoc} */
bool logger_internal_is_delivering(void) {
  return is_delivering;
}

/** {@inheritdoc} */
bool logger_internal_enter_delivery(void) {
  if (is_delivering) {
    return false;
  }
  is_delivering = true;
  return true;
}

/** {@inheritdoc} */
void logger_internal_leave_delivery(void) {
  is_delivering = false;
}

/**
 * Tell whether a destination can take messages: it has a function and a level.
 *
 * @param const struct logger_destination *destination
 *   The destination, or NULL.
 *
 * @return bool
 *   true when it can; otherwise false.
 */
static bool destination_is_valid(const struct logger_destination *destination) {
  if (destination == NULL || destination->write_message == NULL) {
    return false;
  }
  return logger_internal_is_level(destination->lowest_level);
}

/**
 * Find a destination by its address.
 *
 * @param const struct logger_destination *destination
 *   The destination.
 *
 * @return size_t
 *   Its index, or destination_count when it isn't there.
 */
static size_t find_destination(const struct logger_destination *destination) {
  for (size_t i = 0; i < destination_count; i++) {
    if (destinations[i] == destination) {
      return i;
    }
  }
  return destination_count;
}

/** {@inheritdoc} */
bool logger_internal_has_destination(const struct logger_destination *destination) {
  size_t index = find_destination(destination);
  return index < destination_count;
}

/**
 * Take a destination out of the list. The others keep their order.
 *
 * @param size_t index
 *   Its index.
 */
static void remove_destination_at(size_t index) {
  destination_count--;
  for (size_t i = index; i < destination_count; i++) {
    destinations[i] = destinations[i + 1];
  }
}

/** {@inheritdoc} */
enum logger_status logger_add_destination(const struct logger_destination *destination) {
  if (is_delivering) {
    return LOGGER_INSIDE_A_MESSAGE;
  }
  if (!destination_is_valid(destination)) {
    return LOGGER_BAD_ARGUMENT;
  }
  if (logger_internal_has_destination(destination)) {
    return LOGGER_ADDED_ALREADY;
  }
  if (destination_count == LOGGER_DESTINATION_LIMIT) {
    return LOGGER_NO_ROOM;
  }
  destinations[destination_count] = destination;
  destination_count++;
  return LOGGER_OK;
}

/** {@inheritdoc} */
bool logger_is_on(enum logger_level level) {
  if (!logger_internal_is_level(level)) {
    return false;
  }
  size_t place = 0;
  const struct logger_destination *first = logger_internal_next_destination(level, &place);
  return first != NULL;
}

/** {@inheritdoc} */
enum logger_status logger_remove_destination(const struct logger_destination *destination) {
  if (is_delivering) {
    return LOGGER_INSIDE_A_MESSAGE;
  }
  if (destination == NULL) {
    return LOGGER_BAD_ARGUMENT;
  }
  size_t index = find_destination(destination);
  if (index == destination_count) {
    return LOGGER_NOT_ADDED;
  }
  remove_destination_at(index);
  return LOGGER_OK;
}
