/**
 * @file receiver.h
 * @brief A destination that keeps its last message, and loses it when a test asks
 *   for that; and the checks that several groups of tests share.
 */

#ifndef RECEIVER_H
#define RECEIVER_H

#include <stddef.h>
#include "../include/logger.h"

/**
 * What a destination of the tests got.
 */
struct receiver {

  /**
   * How many messages came.
   *
   * @var int message_count.
   */
  int message_count;

  /**
   * The last one. Its text is a copy in the field below.
   *
   * @var struct logger_message last.
   */
  struct logger_message last;

  /**
   * The text of the last one.
   *
   * @var char text[100].
   */
  char text[100];

  /**
   * What the destination answers: 0, or 1 for a message that is lost.
   *
   * @var int answer.
   */
  int answer;
};

/**
 * Give the destination that hands its messages to a receiver. It changes errno, as a
 * failed call of the system does.
 *
 * @param struct receiver *receiver
 *   The receiver.
 * @param enum logger_level lowest_level
 *   The least important level that it takes.
 *
 * @return struct logger_destination
 *   The destination.
 */
struct logger_destination receiver_destination(struct receiver *receiver, enum logger_level lowest_level);

/**
 * Check what logger_add_destination() gives.
 *
 * @param const struct logger_destination *destination
 *   The destination, or NULL.
 * @param int expected_status
 *   0 or 1.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   0 when it is the expected status; otherwise 1.
 */
int check_add(const struct logger_destination *destination, int expected_status, const char *name);

/**
 * Check what logger_remove_destination() gives.
 *
 * @param const struct logger_destination *destination
 *   The destination, or NULL.
 * @param int expected_status
 *   0 or 1.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   0 when it is the expected status; otherwise 1.
 */
int check_remove(const struct logger_destination *destination, int expected_status, const char *name);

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

#endif // RECEIVER_H
