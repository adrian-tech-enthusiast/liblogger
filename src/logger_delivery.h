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
