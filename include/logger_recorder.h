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
 * @file logger_recorder.h
 * @brief Keeps the messages of a program as text, so that a test can compare them.
 *
 *   struct logger_recorder recorder;
 *   int status = logger_recorder_start(&recorder);
 *   ...
 *   const char *messages = logger_recorder_take(&recorder);
 *   // "ERROR settings: the rate is below 0.\n"
 *   ...
 *   status = logger_recorder_stop(&recorder);
 *
 * Every message is a line, as LOGGER_LONG writes it without a time. So one comparison
 * looks at the level, the source and the text, and whether there was exactly one
 * message. A control character inside a text is a space there, so "one\ntwo" and
 * "one two" give the same line. Nothing is allocated.
 *
 * While a recorder runs, only one thread may log.
 */

#ifndef LOGGER_RECORDER_H
#define LOGGER_RECORDER_H

#include <stddef.h>
#include "logger.h"

/**
 * The bytes of a recorder's text. 64 of them stay free for the line that says how many
 * messages are missing. The others are enough for three of the longest lines, or for many
 * short ones.
 */
#define LOGGER_RECORDER_SIZE 4096

/**
 * A recorder. The program owns it, and it has to stay in its place until
 * logger_recorder_stop(). Its fields are for the library alone.
 */
struct logger_recorder {

  /**
   * The lines.
   *
   * @var char text[LOGGER_RECORDER_SIZE].
   */
  char text[LOGGER_RECORDER_SIZE];

  /**
   * How many bytes they have.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * How many messages found no room.
   *
   * @var size_t missing_count.
   */
  size_t missing_count;

  /**
   * The destination that keeps the messages.
   *
   * @var struct logger_destination destination.
   */
  struct logger_destination destination;
};

/**
 * Start to keep the messages of every level.
 *
 * @param struct logger_recorder *recorder
 *   The recorder. It needs no value before.
 *
 * @return int
 *   0 when it runs. 1 when it is NULL, or runs already: then its lines stay. Also 1
 *   when logger_add_destination() refuses it: there are LOGGER_DESTINATION_LIMIT already,
 *   or the call comes from inside the function of a destination.
 */
int logger_recorder_start(struct logger_recorder *recorder);

/**
 * Give the messages since the start or the last take, and forget them.
 *
 * Neither of the two odd cases looks like silence, so a test that expects "" fails:
 *
 * - "(the recorder isn't running)\n", before a start, after a refused one and after a
 *   stop.
 * - "(messages without room: 3)\n" as the last line, when 3 messages are missing. From
 *   the first one without room on, all are missing, and logger_lost_count() counts
 *   them.
 *
 * @param struct logger_recorder *recorder
 *   The recorder.
 *
 * @return const char*
 *   The lines in their order, each with its line feed. "" when there was no message.
 *   It is valid until the next message, take or start.
 */
const char* logger_recorder_take(struct logger_recorder *recorder);

/**
 * Stop, and leave the recorder to the program. Messages that nobody took are gone, so
 * take them first.
 *
 * @param struct logger_recorder *recorder
 *   The recorder.
 *
 * @return int
 *   0 when it is stopped. 1 when it is NULL, or didn't run. Also 1 when the call comes from
 *   inside the function of a destination: the recorder goes on then.
 */
int logger_recorder_stop(struct logger_recorder *recorder);

#endif // LOGGER_RECORDER_H
