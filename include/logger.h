/**
 * @file logger.h
 * @brief One interface for all messages of a program and its libraries.
 *
 * It is silent until the program names a destination. So a library can log, and
 * still prints nothing by itself.
 *
 * - **Threads:** any thread may log. The program adds and removes destinations
 *   while only one thread runs.
 * - **A log call never fails for its caller,** and errno stays as it was. What
 *   gets lost is counted, see logger_lost_count().
 * - **Not in a signal handler:** a destination may write to a stream, and that
 *   isn't allowed there.
 */

#ifndef LOGGER_H
#define LOGGER_H

#include <stddef.h>

#ifdef __STDC_NO_ATOMICS__
#error "liblogger needs a compiler that has the atomics of C11, <stdatomic.h>."
#endif

/**
 * How many destinations a program can have at once.
 */
#define LOGGER_DESTINATION_LIMIT 8

/**
 * How important a message is: the levels and the numbers of syslog (RFC 5424). A
 * smaller number is more important.
 */
enum logger_level {
  LOGGER_EMERGENCY = 0, // Nothing works any more.
  LOGGER_ALERT = 1,     // Somebody has to act at once.
  LOGGER_CRITICAL = 2,  // An important part has failed.
  LOGGER_ERROR = 3,     // Something failed, and the program goes on.
  LOGGER_WARNING = 4,   // Something looks odd, and nothing has failed.
  LOGGER_NOTICE = 5,    // Something normal that is worth to know.
  LOGGER_INFO = 6,      // What the program does.
  LOGGER_DEBUG = 7      // Details for whoever looks for a mistake.
};

/**
 * A message, as a destination gets it.
 */
struct logger_message {

  /**
   * How important it is.
   *
   * @var enum logger_level level.
   */
  enum logger_level level;

  /**
   * Which part of the program speaks.
   *
   * @var const char *source.
   */
  const char *source;

  /**
   * The text as the caller wrote it, whole, however long it is.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * 1 when the text was too long for the caller's own block, so that its end is
   * missing; otherwise 0.
   *
   * @var int is_cut_off.
   */
  int is_cut_off;
};

/**
 * Takes a message to where it belongs.
 *
 * Several threads can call it at once. The message is only there during the
 * call. When it logs something itself, or calls a library that does, that goes
 * nowhere and counts as lost: otherwise it would call itself without end.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param void *context
 *   The context of the destination.
 *
 * @return int
 *   0, or 1 when the message is lost.
 */
typedef int (*logger_write_function)(const struct logger_message *message, void *context);

/**
 * Where messages go. The program owns it: the logger keeps its address, so it
 * has to stay as it is until logger_remove().
 */
struct logger_destination {

  /**
   * Takes each message there.
   *
   * @var logger_write_function write.
   */
  logger_write_function write;

  /**
   * Handed to the function as it is.
   *
   * @var void *context.
   */
  void *context;

  /**
   * The least important level that it takes. With LOGGER_WARNING it gets the
   * warnings, the errors and everything above.
   *
   * @var enum logger_level lowest_level.
   */
  enum logger_level lowest_level;
};

/**
 * Send a message to each destination that takes its level.
 *
 * The caller builds the text with snprintf(), and hands over what that gave. So
 * nobody has to check it:
 *
 *   int length = snprintf(text, sizeof(text), "only %d runs finished.", count);
 *   logger_log(LOGGER_WARNING, "calibrate", text, length);
 *
 * A level that isn't one of the eight, and NULL for the source or the text, send
 * nothing, and count as a lost message.
 *
 * @param enum logger_level level
 *   How important the message is.
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text.
 * @param int length
 *   What snprintf() gave: when it is larger than the length of the text, the
 *   text was cut off, and the message says so. When it is negative, snprintf()
 *   failed. Then nobody reads the text, and the message says that it could not
 *   be written. 0 for a text that wasn't built with snprintf().
 */
void logger_log(enum logger_level level, const char *source, const char *text, int length);

/**
 * Tell whether anybody listens. A loop that runs often asks before it builds a
 * text that nobody wants.
 *
 * @param enum logger_level level
 *   The level.
 *
 * @return int
 *   1 when a destination takes this level; otherwise 0.
 */
int logger_is_on(enum logger_level level);

/**
 * Add a destination. The messages reach them in the order in which they were
 * added.
 *
 * @param const struct logger_destination *destination
 *   The destination.
 *
 * @return int
 *   0 when it is added. 1 when it is NULL, has no function or an unknown level,
 *   when it is there already, or when there are LOGGER_DESTINATION_LIMIT.
 */
int logger_add(const struct logger_destination *destination);

/**
 * Remove a destination.
 *
 * @param const struct logger_destination *destination
 *   The one that was added, by its address.
 *
 * @return int
 *   0 when it is removed; 1 when it wasn't there.
 */
int logger_remove(const struct logger_destination *destination);

/**
 * Give the number of messages that got lost since the program started. A message
 * counts once for each destination that could not take it.
 *
 * @return size_t
 *   The number of messages.
 */
size_t logger_lost_count(void);

#endif // LOGGER_H
