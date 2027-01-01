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
 * @file logger_recorder.c
 * @brief The destination that keeps the messages as lines, so that a test can compare them.
 *   The test starts it, and logger_delivery.c calls its function.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "../include/logger_recorder.h"
#include "../include/logger_status_codes.h"
#include "logger_destinations.h"
#include "logger_line.h"

/**
 * The room that stays free for the last line, which says how many messages are
 * missing, and for the zero behind it.
 */
#define LAST_LINE_SIZE 64

/**
 * Forget every message.
 *
 * @param struct logger_recorder *recorder
 *   The recorder.
 */
static void forget_messages(struct logger_recorder *recorder) {
  recorder->length = 0;
  recorder->missing_count = 0;
}

/**
 * Tell whether a line still finds room. After the first one that didn't, none does:
 * a gap between two lines would look as if nothing had been there.
 *
 * @param const struct logger_recorder *recorder
 *   The recorder.
 * @param const struct logger_line *line
 *   The line.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool has_room(const struct logger_recorder *recorder, const struct logger_line *line) {
  size_t room = sizeof(recorder->text) - LAST_LINE_SIZE - recorder->length;
  return recorder->missing_count == 0 && line->length <= room;
}

/**
 * Keep a message: the function of the destination.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param void *context
 *   The recorder.
 *
 * @return bool
 *   true when it is kept; false when it finds no room.
 */
static bool keep_message(const struct logger_message *message, void *context) {
  struct logger_recorder *recorder = context;
  struct logger_line line;
  logger_internal_build_line(&line, message, LOGGER_LONG, false);
  if (!has_room(recorder, &line)) {
    recorder->missing_count++;
    return false;
  }
  memcpy(&recorder->text[recorder->length], line.text, line.length);
  recorder->length += line.length;
  return true;
}

/**
 * Write behind the lines how many messages are missing, or only the end of the text.
 *
 * @param struct logger_recorder *recorder
 *   The recorder.
 */
static void end_text(struct logger_recorder *recorder) {
  char *end = &recorder->text[recorder->length];
  end[0] = '\0';
  if (recorder->missing_count > 0) {
    // At most 47 bytes, with a number of 20 digits.
    (void)snprintf(end, LAST_LINE_SIZE, "(messages without room: %zu)\n", recorder->missing_count);
  }
}

/** {@inheritdoc} */
enum logger_status logger_recorder_start(struct logger_recorder *recorder) {
  if (recorder == NULL) {
    return LOGGER_BAD_ARGUMENT;
  }

  // The lines of one that is running stay. A new one has no value yet that could be
  // asked, so only the list of destinations knows it.
  if (logger_internal_has_destination(&recorder->destination)) {
    return LOGGER_ADDED_ALREADY;
  }
  forget_messages(recorder);
  recorder->destination.write_message = keep_message;
  recorder->destination.context = recorder;
  recorder->destination.lowest_level = LOGGER_DEBUG;
  return logger_add_destination(&recorder->destination);
}

/** {@inheritdoc} */
const char* logger_recorder_take(struct logger_recorder *recorder) {
  if (recorder == NULL || !logger_internal_has_destination(&recorder->destination)) {
    return "(the recorder isn't running)\n";
  }
  end_text(recorder);
  forget_messages(recorder);
  return recorder->text;
}

/** {@inheritdoc} */
enum logger_status logger_recorder_stop(struct logger_recorder *recorder) {
  if (recorder == NULL) {
    return LOGGER_BAD_ARGUMENT;
  }
  return logger_remove_destination(&recorder->destination);
}
