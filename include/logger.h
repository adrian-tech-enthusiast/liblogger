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
 * @file logger.h
 * @brief One interface for all messages of a program and its libraries.
 *
 * A message goes to every destination that takes its level. Until the program names a
 * destination, there is none. So a library can log, and still prints nothing by itself.
 *
 * - Threads: any thread may log. The program adds and removes a destination while
 *   no other thread logs, calls logger_is_on(), adds or removes: the list of the
 *   destinations has no lock.
 * - A log call never fails for its caller, and errno stays as it was. What
 *   gets lost is counted, see logger_lost_count().
 * - Not in a signal handler: a destination may write to a stream, and that
 *   isn't allowed there.
 *
 * @see https://www.rfc-editor.org/rfc/rfc5424
 *   The Syslog Protocol (2009), section 6.2.1, for the levels.
 * @see https://www.php-fig.org/psr/psr-3/
 *   PSR-3: Logger Interface, section 1.1, for the idea of one interface that all
 *   libraries share.
 */

#ifndef LOGGER_H
#define LOGGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "logger_status_codes.h"

/**
 * How many destinations a program can have at once.
 */
#define LOGGER_DESTINATION_LIMIT 8

/**
 * The most bytes of a line, with its line feed. A longer one is cut, and ends with
 * " [cut off]".
 */
#define LOGGER_LINE_SIZE 1024

/**
 * The room for the text of a time, with the zero at its end.
 */
#define LOGGER_TIME_SIZE 64

/**
 * How important a message is: the levels of syslog with their numbers, which are
 * the severities of RFC 5424, section 6.2.1, table 2. A smaller number is more
 * important.
 */
enum logger_level {

  /**
   * Nothing works any more.
   */
  LOGGER_EMERGENCY = 0,

  /**
   * Somebody has to act at once.
   */
  LOGGER_ALERT = 1,

  /**
   * An important part has failed.
   */
  LOGGER_CRITICAL = 2,

  /**
   * Something failed, and the program goes on.
   */
  LOGGER_ERROR = 3,

  /**
   * Something looks odd, and nothing has failed.
   */
  LOGGER_WARNING = 4,

  /**
   * Something normal that is worth knowing.
   */
  LOGGER_NOTICE = 5,

  /**
   * What the program does.
   */
  LOGGER_INFO = 6,

  /**
   * Details for whoever looks for a mistake.
   */
  LOGGER_DEBUG = 7,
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
   * true when the text was too long for the caller's own block, so that its end is
   * missing; otherwise false.
   *
   * @var bool is_cut_off.
   */
  bool is_cut_off;
};

/**
 * Takes a message to where it belongs.
 *
 * The level is one of the eight, and the source and the text aren't NULL.
 *
 * Several threads can call it at once. The message is only there during the
 * call. When it logs something itself, or calls a library that does, that goes
 * nowhere: otherwise it would call itself without end. It counts as lost when a
 * destination takes its level. The function can't add or remove a destination
 * either.
 *
 * It has to return. After a longjmp() out of it, every later message of that thread is
 * lost.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param void *context
 *   The context of the destination.
 *
 * @return bool
 *   true when the message is where it belongs; false when it is lost.
 */
typedef bool (*logger_write_function)(const struct logger_message *message, void *context);

/**
 * Where messages go. The program owns it: the logger keeps its address, so it has to
 * stay in its place, and as it is, until logger_remove_destination().
 */
struct logger_destination {

  /**
   * Takes each message there.
   *
   * The name isn't "write": POSIX lets write() be a macro. A call of a field with
   * that name wouldn't compile then.
   *
   * @var logger_write_function write_message.
   */
  logger_write_function write_message;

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
   * A field that is left out is 0, which is LOGGER_EMERGENCY: such a destination
   * gets nearly nothing.
   *
   * @var enum logger_level lowest_level.
   */
  enum logger_level lowest_level;
};

/**
 * Writes the time as a text, such as "2026-12-22 21:05:12".
 *
 * The library reads no clock. Several threads can call the function at once, so
 * it can't use gmtime(), which has one hidden block for all of them.
 *
 * @param char *text_out
 *   Gets the text. All its bytes are 0 before. A time that fills them all loses its last
 *   byte, and the line doesn't say so.
 * @param size_t size
 *   The room, LOGGER_TIME_SIZE.
 *
 * @return bool
 *   true when the text is there. false when there is no time: then the line has none.
 */
typedef bool (*logger_time_function)(char *text_out, size_t size);

/**
 * What a line looks like.
 */
enum logger_form {

  /**
   * For a screen: "Warning: the text".
   */
  LOGGER_SHORT,

  /**
   * For a file: "2026-12-22 21:05:12 WARNING source: the text".
   */
  LOGGER_LONG,
};

/**
 * A stream for messages, see logger_stream_destination(). The program owns it, and it
 * has to stay in its place until logger_remove_destination(). Each message reads its
 * fields again, so the program can change them while no other thread logs.
 */
struct logger_stream {

  /**
   * The stream, such as stderr. The program opens it, and closes it only after
   * logger_remove_destination().
   *
   * @var FILE *stream.
   */
  FILE *stream;

  /**
   * What a line looks like.
   *
   * @var enum logger_form form.
   */
  enum logger_form form;

  /**
   * Writes the time for the long form, or NULL for lines without one.
   *
   * @var logger_time_function write_time.
   */
  logger_time_function write_time;
};

/**
 * Send a message to each destination that takes its level.
 *
 * It takes the level first, as the method log() of PSR-3 does, section 1.1.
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
 */
void logger_log(enum logger_level level, const char *source, const char *text);

/**
 * Send a message whose text snprintf() has written already: this function formats
 * nothing. With the number that snprintf() returned, it sees by itself whether the text
 * was cut off, could not be written, or isn't the one that snprintf() wrote:
 *
 *   int length = snprintf(text, sizeof(text), "only %d runs finished.", count);
 *   logger_log_formatted(LOGGER_WARNING, "calibrate", text, length);
 *
 * It sends nothing in the same cases as logger_log().
 *
 * @param enum logger_level level
 *   How important the message is.
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text.
 * @param int length
 *   The number that snprintf() returned: how long the whole text is, also when the array
 *   had no room for all of it.
 *
 *   - When it is larger than the length of the text, the message says that the text was
 *     cut off.
 *   - When it is smaller, it isn't what snprintf() returned, such as the 3 in
 *     logger_log_formatted(level, source, "only %d runs finished.", 3). The message says that
 *     it is longer than its given length, and the text isn't sent.
 *   - When it is negative, snprintf() failed. Then nobody reads the text, and the message
 *     says that it could not be written.
 *   - Nobody notices another number: sizeof(text) calls every text cut off, and strlen(text)
 *     none.
 */
void logger_log_formatted(enum logger_level level, const char *source, const char *text, int length);

/**
 * Tell whether anybody listens. A loop that runs often asks before it builds a
 * text that nobody wants.
 *
 * Inside the function of a destination the answer is the same, although a message from
 * there goes nowhere.
 *
 * @param enum logger_level level
 *   The level.
 *
 * @return bool
 *   true when a destination takes this level; otherwise false.
 */
bool logger_is_on(enum logger_level level);

/**
 * Add a destination. The messages reach them in the order in which they were
 * added.
 *
 * @param const struct logger_destination *destination
 *   The destination. The logger keeps its address, so it stays in its place until
 *   logger_remove_destination(), and so does the struct logger_stream in it. A local
 *   variable of a function that returns before is gone too early.
 *
 * @return enum logger_status
 *   LOGGER_OK when it is added. LOGGER_INSIDE_A_MESSAGE when the call comes from the function of
 *   a destination. LOGGER_BAD_ARGUMENT when it is NULL, or has no function or an unknown level.
 *   LOGGER_ADDED_ALREADY when it is there, and LOGGER_NO_ROOM when there are
 *   LOGGER_DESTINATION_LIMIT others. The first one that fits is the answer.
 */
enum logger_status logger_add_destination(const struct logger_destination *destination);

/**
 * Remove a destination.
 *
 * @param const struct logger_destination *destination
 *   The one that was added, by its address.
 *
 * @return enum logger_status
 *   LOGGER_OK when it is removed. LOGGER_INSIDE_A_MESSAGE when the call comes from the function of
 *   a destination: the next one would miss the message. LOGGER_BAD_ARGUMENT when it is NULL, and
 *   LOGGER_NOT_ADDED when it isn't there.
 */
enum logger_status logger_remove_destination(const struct logger_destination *destination);

/**
 * Give the number of messages that got lost since the program started.
 *
 * - A message counts once for each destination that could not take it.
 * - A wrong call counts once, however many destinations there are. So does a message
 *   that a destination logs itself, when a destination takes its level.
 *
 * @return size_t
 *   The number of messages.
 */
size_t logger_lost_count(void);

/**
 * Give the destination that writes each message to a stream, as one line.
 *
 * - One line is one write, so the lines of two threads never mix. Then the
 *   stream is flushed: a program that crashes has its last lines in the file.
 * - Each control character becomes a space, so that a message stays one line, and
 *   can't give a command to a terminal that reads UTF-8. Those from U+0080 to U+009F
 *   have two bytes there, and become two spaces.
 * - A text that was cut off, by the caller or by LOGGER_LINE_SIZE, ends with
 *   " [cut off]". The cut never stands in the middle of a letter of UTF-8.
 * - A disk that fills up can leave half a line. The next message that goes
 *   through stands right behind it.
 * - A pipe whose reader is gone ends the program, with the signal SIGPIPE of POSIX.
 *   When the program ignores this signal, the message counts as lost.
 * - Without a buffer, each lost message counts. stderr has none, and
 *   setvbuf(stream, NULL, _IONBF, 0) takes it from a file. That costs no time,
 *   because each line is flushed anyway. With a buffer, the flush of one thread
 *   takes the lines of others along: when several threads write to a full disk,
 *   many lost messages can be missing in logger_lost_count().
 *
 * @param struct logger_stream *stream
 *   The stream. The destination keeps its address.
 * @param enum logger_level lowest_level
 *   The least important level that it takes.
 *
 * @return struct logger_destination
 *   The destination. When the stream is NULL, has no FILE or an unknown form, it has
 *   no function, and logger_add_destination() answers LOGGER_BAD_ARGUMENT.
 */
struct logger_destination logger_stream_destination(struct logger_stream *stream, enum logger_level lowest_level);

#endif // LOGGER_H
