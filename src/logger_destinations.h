/**
 * @file logger_destinations.h
 * @brief What the other files ask the list of destinations: logger_delivery.c who takes a
 *   level, and logger_recorder.c whether its own destination is there.
 */

#ifndef LOGGER_DESTINATIONS_H
#define LOGGER_DESTINATIONS_H

#include <stddef.h>
#include "../include/logger.h"

/**
 * Tell whether a level is one of the eight.
 *
 * @param enum logger_level level
 *   The level.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
int logger_internal_is_level(enum logger_level level);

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
 * Hold the list as it is while a message goes to its destinations. Until
 * logger_internal_release_destinations(), a destination on this thread can't add or
 * remove one: the next one would miss the message.
 *
 * @return int
 *   0 when the list is held. 1 when this thread holds it already, because a destination
 *   logs a message itself.
 */
int logger_internal_hold_destinations(void);

/**
 * Let the list change again.
 */
void logger_internal_release_destinations(void);

/**
 * Tell whether a destination is in the list.
 *
 * @param const struct logger_destination *destination
 *   The destination. Only its address is compared, so nothing of it is read.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
int logger_internal_has_destination(const struct logger_destination *destination);

#endif // LOGGER_DESTINATIONS_H
