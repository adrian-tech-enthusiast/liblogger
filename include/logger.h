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
 * The size of an array for a line of logger_write_line(): the most bytes of a line, and the zero
 * byte behind them.
 */
#define LOGGER_LINE_TEXT_SIZE (LOGGER_LINE_SIZE + 1)

/**
 * The most bytes of a path that logger_log_file() shows. Of a longer one it shows the end, which
 * has the name of the file.
 */
#define LOGGER_PATH_LENGTH 450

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
   * The text as the caller wrote it, whole, however long it is. Only logger_log_text()
   * cuts one, see below.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * true when the text of logger_log_text() was too long, so that its end is missing;
   * otherwise false.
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
 * The library reads no clock: logger_set_time() gets this function. Several threads can call
 * it at once, so it can't use gmtime(), which has one hidden block for all of them.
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
   * For a file: "2026-12-22 21:05:12 WARNING source: the text". The time is there when
   * logger_set_time() has a function for it.
   */
  LOGGER_LONG,
};

/**
 * Send a message to each destination that takes its level.
 *
 * It takes the level first, as the method log() of PSR-3 does, section 1.1.
 *
 * A level that isn't one of the eight, and NULL for the source or the text, send
 * nothing, and count as a lost message.
 *
 * For a text with numbers in it, see logger_log_text() in logger_rule_exceptions.h.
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
 * Send an error: something failed, and the program goes on. It is logger_log() with the level
 * LOGGER_ERROR.
 *
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text. It is no format: a "%" in it is a letter like any other.
 */
void logger_error(const char *source, const char *text);

/**
 * Send a warning: something looks odd, and nothing has failed. It is logger_log() with the level
 * LOGGER_WARNING.
 *
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text. It is no format.
 */
void logger_warning(const char *source, const char *text);

/**
 * Say what the program does. It is logger_log() with the level LOGGER_INFO.
 *
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text. It is no format.
 */
void logger_info(const char *source, const char *text);

/**
 * Give details for whoever looks for a mistake. It is logger_log() with the level LOGGER_DEBUG.
 *
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text. It is no format.
 */
void logger_debug(const char *source, const char *text);

/**
 * Send a message about a file: what happened, which file it is, and why.
 *
 *   logger_log_file(LOGGER_ERROR, "settings", "cannot open", path, strerror(errno));
 *   // cannot open '/etc/settings.csv': No such file or directory.
 *
 * - There is one full stop at the end, also when the reason has one already.
 * - A path of more than LOGGER_PATH_LENGTH bytes is shown from a later letter on, up to its end.
 * - None of the three texts is a format, so a "%" in a path is a letter like any other.
 * - When nobody takes the level, nothing is put together.
 *
 * It sends nothing in the same cases as logger_log(), and also without a path. errno stays as it
 * was.
 *
 * @param enum logger_level level
 *   How important the message is.
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   What happened, without the path and without a colon, such as "cannot open". With a text that
 *   is so long that the path and the reason don't fit, the end of the message is cut, and it says
 *   so.
 * @param const char *path
 *   The path of the file.
 * @param const char *reason
 *   Why, such as what strerror() says, or the sentence of a status. With NULL or an empty text, the
 *   message ends behind the path: text 'path'.
 */
void logger_log_file(enum logger_level level, const char *source, const char *text, const char *path, const char *reason);

/**
 * Tell whether anybody listens. A program asks before it builds a text that takes long, and
 * that nobody may want. logger_log_text() asks by itself.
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
 * Add a destination with a function of your own. For a stream, logger_add_stream() needs no
 * function. The messages reach them in the order in which they were
 * added.
 *
 * @param const struct logger_destination *destination
 *   The destination. The logger keeps its address, so it stays in its place until
 *   logger_remove_destination(). A local variable of a function that returns before is gone too
 *   early.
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
 * Write each message to a stream too, as one line. The library keeps all that it needs for it, so
 * there is nothing that has to stay in its place.
 *
 * - One line is one write, so the lines of two threads never mix. Then the
 *   stream is flushed: a program that crashes has its last lines in the file.
 * - The line is the one that logger_write_line() gives.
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
 * A stream is a destination too: it counts for LOGGER_DESTINATION_LIMIT, and is added and removed
 * while no other thread logs.
 *
 * @param FILE *stream
 *   The stream, such as stderr. The program opens it, and closes it only after
 *   logger_remove_stream().
 * @param enum logger_level lowest_level
 *   The least important level that it gets. With LOGGER_WARNING it gets the warnings, the errors
 *   and everything above.
 * @param enum logger_form form
 *   What a line looks like.
 *
 * @return enum logger_status
 *   LOGGER_OK when it is added. LOGGER_INSIDE_A_MESSAGE when the call comes from the function of
 *   a destination. LOGGER_BAD_ARGUMENT when the stream is NULL, such as one that fopen() couldn't
 *   open, or the level or the form is unknown. LOGGER_ADDED_ALREADY when the stream is there, and
 *   LOGGER_NO_ROOM when there are LOGGER_DESTINATION_LIMIT destinations. The first one that fits
 *   is the answer.
 */
enum logger_status logger_add_stream(FILE *stream, enum logger_level lowest_level, enum logger_form form);

/**
 * Write no message to a stream any more. The program can close it then.
 *
 * @param const FILE *stream
 *   The stream that was added.
 *
 * @return enum logger_status
 *   LOGGER_OK when it is removed. LOGGER_INSIDE_A_MESSAGE when the call comes from the function of
 *   a destination. LOGGER_BAD_ARGUMENT when it is NULL, and LOGGER_NOT_ADDED when it isn't there.
 */
enum logger_status logger_remove_stream(const FILE *stream);

/**
 * Say who writes the time of a line in the long form, for all streams and for
 * logger_write_line(). Before the first call, such a line has no time.
 *
 * Call it while no other thread logs, as logger_add_stream().
 *
 * @param logger_time_function write_time
 *   The function. With NULL, the lines have no time again.
 */
void logger_set_time(logger_time_function write_time);

/**
 * Write a message as the line that a stream gets: for a destination of your own, or for a test
 * that compares one.
 *
 * - Each control character becomes one space, so that a message stays one line, and can't give a
 *   command to a terminal. Those from U+0080 to U+009F have two bytes in UTF-8, and become one
 *   space too.
 * - A line has LOGGER_LINE_SIZE bytes at most. A longer one is cut, and ends with " [cut off]". So
 *   does a message whose is_cut_off is true. The cut never stands in the middle of a letter of
 *   UTF-8.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param enum logger_form form
 *   What the line looks like.
 * @param char *line_out
 *   Receives the line with its line feed, and a zero byte behind it. It is an empty text when the
 *   call is refused. It may be the memory of the message's text or source, which are read first.
 * @param size_t size
 *   The size of the array: LOGGER_LINE_TEXT_SIZE or more, so that each line has room in it.
 *
 * @return size_t
 *   The number of bytes of the line, without the zero byte. 0 when the call is refused: the array
 *   is smaller, a pointer is NULL, or the level or the form is unknown.
 */
size_t logger_write_line(const struct logger_message *message, enum logger_form form, char *line_out, size_t size);

#endif // LOGGER_H
