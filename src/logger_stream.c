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
 * @file logger_stream.c
 * @brief The streams that get each message as one line. The program adds them, and
 *   logger_delivery.c calls the function of their destination.
 */

#include <stdbool.h>
#include <stdio.h>
#include "../include/logger.h"
#include "../include/logger_status_codes.h"
#include "logger_destinations.h"
#include "logger_line.h"

/**
 * A stream that was added.
 */
struct stream_entry {

  /**
   * The stream; NULL when nobody uses this entry.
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
   * The destination that writes to it.
   *
   * @var struct logger_destination destination.
   */
  struct logger_destination destination;
};

/**
 * The streams. They have no lock: the program changes them while no other thread logs.
 */
static struct stream_entry entries[LOGGER_DESTINATION_LIMIT] = {{.stream = NULL}};

/**
 * Find the entry of a stream.
 *
 * @param const FILE *stream
 *   The stream; NULL for an entry that nobody uses.
 *
 * @return struct stream_entry*
 *   The first one that fits; NULL when there is none.
 */
static struct stream_entry* find_entry(const FILE *stream) {
  for (size_t i = 0; i < LOGGER_DESTINATION_LIMIT; i++) {
    if (entries[i].stream == stream) {
      return &entries[i];
    }
  }
  return NULL;
}

/**
 * Write a message to a stream, and flush it: the function of the destination.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param void *context
 *   The entry of the stream.
 *
 * @return bool
 *   true when the line is written; false when it is lost.
 */
static bool write_to_stream(const struct logger_message *message, void *context) {
  const struct stream_entry *entry = context;
  struct logger_line line;
  logger_internal_build_line(&line, message, entry->form, true);

  // One call for the whole line: C locks the stream for it, so the lines of two
  // threads never mix. ferror() would still tell of an error from long ago.
  size_t written_count = fwrite(line.text, 1, line.length, entry->stream);
  int flush_status = fflush(entry->stream);
  return written_count == line.length && flush_status == 0;
}

/**
 * Give a stream the first entry that nobody uses, and add its destination.
 *
 * @param FILE *stream
 *   The stream. It has no entry yet.
 * @param enum logger_level lowest_level
 *   The least important level that it gets.
 * @param enum logger_form form
 *   What a line looks like.
 *
 * @return enum logger_status
 *   LOGGER_OK when it is added. LOGGER_NO_ROOM when there are LOGGER_DESTINATION_LIMIT
 *   destinations, and the entry stays free.
 */
static enum logger_status fill_entry(FILE *stream, enum logger_level lowest_level, enum logger_form form) {
  struct stream_entry *entry = find_entry(NULL);
  if (entry == NULL) {
    return LOGGER_NO_ROOM;
  }
  const struct logger_destination destination = {.write_message = write_to_stream, .context = entry, .lowest_level = lowest_level};
  entry->form = form;
  entry->destination = destination;
  enum logger_status status = logger_add_destination(&entry->destination);
  entry->stream = (status == LOGGER_OK) ? stream : NULL;
  return status;
}

/** {@inheritdoc} */
enum logger_status logger_add_stream(FILE *stream, enum logger_level lowest_level, enum logger_form form) {
  if (logger_internal_is_delivering()) {
    return LOGGER_INSIDE_A_MESSAGE;
  }
  if (stream == NULL || !logger_internal_is_level(lowest_level) || !logger_internal_is_form(form)) {
    return LOGGER_BAD_ARGUMENT;
  }
  const struct stream_entry *same = find_entry(stream);
  return (same == NULL) ? fill_entry(stream, lowest_level, form) : LOGGER_ADDED_ALREADY;
}

/** {@inheritdoc} */
enum logger_status logger_remove_stream(const FILE *stream) {
  if (logger_internal_is_delivering()) {
    return LOGGER_INSIDE_A_MESSAGE;
  }
  if (stream == NULL) {
    return LOGGER_BAD_ARGUMENT;
  }
  struct stream_entry *entry = find_entry(stream);
  if (entry == NULL) {
    return LOGGER_NOT_ADDED;
  }
  entry->stream = NULL;
  return logger_remove_destination(&entry->destination);
}
