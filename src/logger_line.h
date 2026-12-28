/**
 * @file logger_line.h
 * @brief What logger_stream.c and logger_recorder.c call to write a message as one line of
 *   text.
 */

#ifndef LOGGER_LINE_H
#define LOGGER_LINE_H

#include "../include/logger.h"

/**
 * A line.
 */
struct logger_line {

  /**
   * Its letters, without a zero at the end.
   *
   * @var char text[LOGGER_LINE_SIZE].
   */
  char text[LOGGER_LINE_SIZE];

  /**
   * How many bytes they have.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * 1 when a part of the message is missing; otherwise 0.
   *
   * @var int is_cut_off.
   */
  int is_cut_off;
};

/**
 * Write a message into a line, with its line feed.
 *
 * @param struct logger_line *line
 *   Receives the line. What was in it is gone.
 * @param const struct logger_message *message
 *   The message.
 * @param enum logger_form form
 *   What the line looks like.
 * @param logger_time_function write_time
 *   Writes the time for the long form, or NULL for a line without one.
 */
void logger_internal_build_line(struct logger_line *line, const struct logger_message *message, enum logger_form form, logger_time_function write_time);

#endif // LOGGER_LINE_H
