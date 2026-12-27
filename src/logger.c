/**
 * @file logger.c
 * @brief The list of destinations, and the way of a message to each of them.
 */

#ifdef __STDC_NO_ATOMICS__
#error "liblogger needs a compiler that has the atomics of C11, <stdatomic.h>."
#endif

#include <errno.h>
#include <stdatomic.h>
#include <string.h>
#include "../include/logger.h"
#include "logger_destinations.h"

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
 * Count a message that got lost.
 */
static void count_lost_message(void) {
  atomic_fetch_add(&lost_count, 1);
}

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
 * Tell whether a destination takes the messages of a level.
 *
 * @param const struct logger_destination *destination
 *   The destination.
 * @param enum logger_level level
 *   The level, one of the eight.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
static int destination_takes_level(const struct logger_destination *destination, enum logger_level level) {
  return level <= destination->lowest_level;
}

/**
 * Hand a message to a destination, and count it when it gets lost there.
 *
 * @param const struct logger_destination *destination
 *   The destination.
 * @param const struct logger_message *message
 *   The message.
 */
static void destination_write(const struct logger_destination *destination, const struct logger_message *message) {
  int status = destination->write_message(message, destination->context);
  if (status != 0) {
    count_lost_message();
  }
}

/**
 * Hand a message to each destination that takes its level.
 *
 * @param const struct logger_message *message
 *   The message.
 */
static void message_send(const struct logger_message *message) {
  // The caller may still want to look at the error that it is logging.
  int error_number = errno;
  is_inside_destination = 1;
  for (size_t i = 0; i < destination_count; i++) {
    if (destination_takes_level(destinations[i], message->level)) {
      destination_write(destinations[i], message);
    }
  }
  is_inside_destination = 0;
  errno = error_number;
}

/**
 * Tell whether a message goes to a destination. One that would, and can't, counts as
 * lost.
 *
 * @param enum logger_level level
 *   How important it is.
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text. Nobody reads it here.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
static int message_is_allowed(enum logger_level level, const char *source, const char *text) {
  // A wrong call counts, whether anybody listens or not.
  if (!is_level(level) || source == NULL || text == NULL) {
    count_lost_message();
    return 0;
  }
  if (!logger_is_on(level)) {
    return 0;
  }

  // A destination that logs would call itself without end.
  if (is_inside_destination != 0) {
    count_lost_message();
    return 0;
  }
  return 1;
}

/** {@inheritdoc} */
void logger_log(enum logger_level level, const char *source, const char *text) {
  if (!message_is_allowed(level, source, text)) {
    return;
  }
  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = 0};
  message_send(&message);
}

/** {@inheritdoc} */
void logger_log_formatted(enum logger_level level, const char *source, const char *text, int length) {
  if (!message_is_allowed(level, source, text)) {
    return;
  }

  // After a failed snprintf() the text may have no end.
  if (length < 0) {
    logger_log(level, source, "(this message could not be written)");
    return;
  }
  size_t text_length = strlen(text);
  int is_cut_off = text_length < (size_t)length;
  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = is_cut_off};
  message_send(&message);
}

/** {@inheritdoc} */
int logger_is_on(enum logger_level level) {
  if (!is_level(level)) {
    return 0;
  }
  for (size_t i = 0; i < destination_count; i++) {
    if (destination_takes_level(destinations[i], level)) {
      return 1;
    }
  }
  return 0;
}

/**
 * Tell whether a destination can take messages: it has a function and a level.
 *
 * @param const struct logger_destination *destination
 *   The destination, or NULL.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
static int destination_is_valid(const struct logger_destination *destination) {
  if (destination == NULL || destination->write_message == NULL) {
    return 0;
  }
  return is_level(destination->lowest_level);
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
int logger_internal_has_destination(const struct logger_destination *destination) {
  size_t index = find_destination(destination);
  return index < destination_count;
}

/** {@inheritdoc} */
int logger_add_destination(const struct logger_destination *destination) {
  if (!destination_is_valid(destination)) {
    return 1;
  }

  // message_send() is going through the list.
  if (is_inside_destination != 0) {
    return 1;
  }
  if (logger_internal_has_destination(destination) || destination_count == LOGGER_DESTINATION_LIMIT) {
    return 1;
  }
  destinations[destination_count] = destination;
  destination_count++;
  return 0;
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
int logger_remove_destination(const struct logger_destination *destination) {
  // message_send() is going through the list, and would skip the next one.
  if (is_inside_destination != 0) {
    return 1;
  }
  size_t index = find_destination(destination);
  if (index == destination_count) {
    return 1;
  }
  remove_destination_at(index);
  return 0;
}

/** {@inheritdoc} */
size_t logger_lost_count(void) {
  return atomic_load(&lost_count);
}
