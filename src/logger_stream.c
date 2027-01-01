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
 * @brief The destination that writes each message to a stream, as one line. The program adds
 *   it, and logger_delivery.c calls its function.
 */

#include <stdbool.h>
#include <stdio.h>
#include "../include/logger.h"
#include "logger_line.h"

/**
 * Tell whether lines can be written to a stream: it is there, and its form is one
 * of the two.
 *
 * @param const struct logger_stream *stream
 *   The stream, or NULL.
 *
 * @return bool
 *   true when they can; otherwise false.
 */
static bool is_usable_stream(const struct logger_stream *stream) {
  if (stream == NULL || stream->stream == NULL) {
    return false;
  }
  return stream->form == LOGGER_SHORT || stream->form == LOGGER_LONG;
}

/**
 * Write a line to a stream, and flush it.
 *
 * @param const struct logger_line *line
 *   The line, with its line feed.
 * @param FILE *stream
 *   The stream.
 *
 * @return bool
 *   true when it is written; false when it is lost.
 */
static bool line_write(const struct logger_line *line, FILE *stream) {
  // One call for the whole line: C locks the stream for it, so the lines of two
  // threads never mix. ferror() would still tell of an error from long ago.
  size_t written_count = fwrite(line->text, 1, line->length, stream);
  int flush_status = fflush(stream);
  return written_count == line->length && flush_status == 0;
}

/**
 * Write a message to a stream: the function of the destination.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param void *context
 *   The struct logger_stream.
 *
 * @return bool
 *   true when the line is written; false when it is lost.
 */
static bool write_to_stream(const struct logger_message *message, void *context) {
  const struct logger_stream *stream = context;

  // It belongs to the program, which can have changed it since the start.
  if (!is_usable_stream(stream)) {
    return false;
  }
  struct logger_line line;
  logger_internal_build_line(&line, message, stream->form, stream->write_time);
  return line_write(&line, stream->stream);
}

/** {@inheritdoc} */
struct logger_destination logger_stream_destination(struct logger_stream *stream, enum logger_level lowest_level) {
  struct logger_destination destination = {.write_message = NULL, .context = stream, .lowest_level = lowest_level};
  if (is_usable_stream(stream)) {
    destination.write_message = write_to_stream;
  }
  return destination;
}
