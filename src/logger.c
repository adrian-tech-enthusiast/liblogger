#include <errno.h>
#include <stdatomic.h>
#include <string.h>
#include "../include/logger.h"

/**
 * The destinations, in the order in which they were added. They only change
 * while one thread runs.
 */
static const struct logger_destination *destinations[LOGGER_DESTINATION_LIMIT] = {NULL};

/**
 * How many of them there are.
 */
static size_t destination_count = 0;

/**
 * The messages that got lost, on all threads.
 */
static atomic_size_t lost_count = 0;

/**
 * 1 while this thread is inside a destination.
 */
static _Thread_local int is_inside_destination = 0;

/**
 * Tell whether a level is one of the eight.
 *
 * @param enum logger_level level
 *   The level.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_level(enum logger_level level) {
  int number = (int)level;
  return number >= LOGGER_EMERGENCY && number <= LOGGER_DEBUG;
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

/**
 * Hand a message to each destination that takes its level.
 *
 * @param const struct logger_message *message
 *   The message.
 */
static void send_message(const struct logger_message *message) {
  is_inside_destination = 1;
  for (size_t i = 0; i < destination_count; i++) {
    const struct logger_destination *destination = destinations[i];
    if (message->level > destination->lowest_level) {
      continue;
    }
    int status = destination->write_message(message, destination->context);
    if (status != 0) {
      atomic_fetch_add(&lost_count, 1);
    }
  }
  is_inside_destination = 0;
}

/** {@inheritdoc} */
void logger_log(enum logger_level level, const char *source, const char *text, int length) {
  // A wrong call counts, whether anybody listens or not.
  if (!is_level(level) || source == NULL || text == NULL) {
    atomic_fetch_add(&lost_count, 1);
    return;
  }
  if (!logger_is_on(level)) {
    return;
  }

  // A destination that logs would call itself without end.
  if (is_inside_destination == 1) {
    atomic_fetch_add(&lost_count, 1);
    return;
  }

  struct logger_message message = {level, source, text, 0};
  if (length < 0) {
    // The text may have no end, so not even strlen() may read it.
    message.text = "(this message could not be written)";
  } else {
    message.is_cut_off = (size_t)length > strlen(text);
  }

  // The caller may still want to look at the error it is logging.
  int error_number = errno;
  send_message(&message);
  errno = error_number;
}

/** {@inheritdoc} */
int logger_is_on(enum logger_level level) {
  if (!is_level(level)) {
    return 0;
  }
  for (size_t i = 0; i < destination_count; i++) {
    if (level <= destinations[i]->lowest_level) {
      return 1;
    }
  }
  return 0;
}

/** {@inheritdoc} */
int logger_add(const struct logger_destination *destination) {
  if (destination == NULL || destination->write_message == NULL || !is_level(destination->lowest_level)) {
    return 1;
  }

  // send_message() is going through the list.
  if (is_inside_destination == 1) {
    return 1;
  }
  size_t index = find_destination(destination);
  if (index < destination_count || destination_count == LOGGER_DESTINATION_LIMIT) {
    return 1;
  }
  destinations[destination_count] = destination;
  destination_count++;
  return 0;
}

/** {@inheritdoc} */
int logger_remove(const struct logger_destination *destination) {
  // send_message() is going through the list, and would skip the next one.
  if (is_inside_destination == 1) {
    return 1;
  }
  size_t index = find_destination(destination);
  if (index == destination_count) {
    return 1;
  }

  // Close the gap, so that the others keep their order.
  destination_count--;
  for (size_t i = index; i < destination_count; i++) {
    destinations[i] = destinations[i + 1];
  }
  return 0;
}

/** {@inheritdoc} */
size_t logger_lost_count(void) {
  return atomic_load(&lost_count);
}
