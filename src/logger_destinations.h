/**
 * @file logger_destinations.h
 * @brief What the library asks about the list of destinations.
 */
#ifndef LOGGER_DESTINATIONS_H
#define LOGGER_DESTINATIONS_H

#include "../include/logger.h"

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
