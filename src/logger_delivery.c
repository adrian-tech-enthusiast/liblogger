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
  int status = destination->write_message(message, destination->context);
  if (status != 0) {
    logger_internal_count_lost_message();
  }
}

/** {@inheritdoc} */
void logger_internal_deliver_message(const struct logger_message *message) {
  // The caller may still want to look at the error that it is logging.
  int error_number = errno;

  // A destination that logs would call itself without end.
  int hold_status = logger_internal_hold_destinations();
  if (hold_status != 0) {
    logger_internal_count_lost_message();
    return;
  }
  size_t place = 0;
  const struct logger_destination *destination = logger_internal_next_destination(message->level, &place);
  while (destination != NULL) {
    deliver_to_destination(destination, message);
    destination = logger_internal_next_destination(message->level, &place);
  }
  logger_internal_release_destinations();
  errno = error_number;
}

/** {@inheritdoc} */
size_t logger_lost_count(void) {
  return atomic_load(&lost_count);
}
