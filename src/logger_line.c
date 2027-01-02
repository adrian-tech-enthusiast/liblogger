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
 * @file logger_line.c
 * @brief A message as one line of text: without control characters, and never cut in the
 *   middle of a letter. logger_stream.c and logger_recorder.c call it, and so can a program.
 */

#include <stdbool.h>
#include <string.h>
#include <utf8.h>
#include "logger_destinations.h"
#include "logger_line.h"

/**
 * What a line says at its end when a part of the text is missing.
 */
static const char cut_mark[] = " [cut off]";

/**
 * The longest line without its line feed.
 */
#define LINE_LIMIT ((size_t)LOGGER_LINE_SIZE - 1)

/**
 * The name of a level, in each of the two forms.
 */
struct level_name {

  /**
   * The name for LOGGER_SHORT.
   *
   * @var const char *short_name.
   */
  const char *short_name;

  /**
   * The name for LOGGER_LONG.
   *
   * @var const char *long_name.
   */
  const char *long_name;
};

/**
 * The names, by the number of the level (RFC 5424, section 6.2.1, table 2).
 */
static const struct level_name level_names[] = {
  [LOGGER_EMERGENCY] = {"Emergency", "EMERGENCY"},
  [LOGGER_ALERT] = {"Alert", "ALERT"},
  [LOGGER_CRITICAL] = {"Critical", "CRITICAL"},
  [LOGGER_ERROR] = {"Error", "ERROR"},
  [LOGGER_WARNING] = {"Warning", "WARNING"},
  [LOGGER_NOTICE] = {"Notice", "NOTICE"},
  [LOGGER_INFO] = {"Info", "INFO"},
  [LOGGER_DEBUG] = {"Debug", "DEBUG"},
};

/**
 * The function that writes the time; NULL for lines without one. It has no lock: the program
 * changes it while no other thread logs.
 */
static logger_time_function time_function = NULL;

/** {@inheritdoc} */
void logger_set_time(logger_time_function write_time) {
  time_function = write_time;
}

/**
 * Add a text to a line, as far as there is room, with a space for each control character.
 * Otherwise a line feed would make a second message, and a name from a file could clear the screen.
 *
 * @param struct logger_line *line
 *   The line.
 * @param const char *text
 *   The text.
 */
static void line_add_text(struct logger_line *line, const char *text) {
  const char *rest = text;
  while (*rest != '\0' && line->length < LINE_LIMIT) {
    line->text[line->length] = utf8_take_clean_byte(&rest);
    line->length++;
  }
  if (*rest != '\0') {
    line->is_cut_off = true;
  }
}

/**
 * Add the time and a space to a line, when there is a time.
 *
 * @param struct logger_line *line
 *   The line.
 */
static void line_add_time(struct logger_line *line) {
  if (time_function == NULL) {
    return;
  }
  char text[LOGGER_TIME_SIZE] = "";
  bool is_known = time_function(text, sizeof(text));

  // strftime() leaves a text without its end when the time doesn't fit.
  text[sizeof(text) - 1] = '\0';
  if (!is_known || text[0] == '\0') {
    return;
  }
  line_add_text(line, text);
  line_add_text(line, " ");
}

/**
 * Add what stands before the text in the long form: the time, the level and the
 * source.
 *
 * @param struct logger_line *line
 *   The line, empty.
 * @param const struct logger_message *message
 *   The message.
 * @param bool has_time
 *   Whether the line has the time.
 */
static void line_add_long_start(struct logger_line *line, const struct logger_message *message, bool has_time) {
  if (has_time) {
    line_add_time(line);
  }
  line_add_text(line, level_names[message->level].long_name);
  line_add_text(line, " ");
  line_add_text(line, message->source);
}

/**
 * Add the mark that a part of the text is missing. It takes the place of the last
 * letters when the line is full. A text that was cut before can end in the middle of a letter too.
 *
 * @param struct logger_line *line
 *   The line.
 */
static void line_add_cut_mark(struct logger_line *line) {
  size_t mark_length = sizeof(cut_mark) - 1;
  size_t last_start = LINE_LIMIT - mark_length;
  size_t most_bytes = (line->length < last_start) ? line->length : last_start;
  line->length = utf8_measure_start(line->text, most_bytes);
  line_add_text(line, cut_mark);
}

/** {@inheritdoc} */
void logger_internal_build_line(struct logger_line *line_out, const struct logger_message *message, enum logger_form form, bool has_time) {
  line_out->length = 0;
  line_out->is_cut_off = message->is_cut_off;
  if (form == LOGGER_LONG) {
    line_add_long_start(line_out, message, has_time);
  } else {
    line_add_text(line_out, level_names[message->level].short_name);
  }
  line_add_text(line_out, ": ");
  line_add_text(line_out, message->text);
  if (line_out->is_cut_off) {
    line_add_cut_mark(line_out);
  }
  line_out->text[line_out->length] = '\n';
  line_out->length++;
}

/** {@inheritdoc} */
bool logger_internal_is_form(enum logger_form form) {
  return form == LOGGER_SHORT || form == LOGGER_LONG;
}

/**
 * Tell whether a message can be written as a line.
 *
 * @param const struct logger_message *message
 *   The message, or NULL.
 *
 * @return bool
 *   true when it is there, and has one of the eight levels, a source and a text; otherwise false.
 */
static bool message_is_whole(const struct logger_message *message) {
  if (message == NULL || message->source == NULL || message->text == NULL) {
    return false;
  }
  return logger_internal_is_level(message->level);
}

/** {@inheritdoc} */
size_t logger_write_line(const struct logger_message *message, enum logger_form form, char *line_out, size_t size) {
  if (line_out == NULL || size == 0) {
    return 0;
  }
  if (size < LOGGER_LINE_TEXT_SIZE || !message_is_whole(message) || !logger_internal_is_form(form)) {
    line_out[0] = '\0';
    return 0;
  }

  // The texts of the message may stand in the memory of the line, so they are read before anything
  // is written.
  struct logger_line line;
  logger_internal_build_line(&line, message, form, true);
  memcpy(line_out, line.text, line.length);
  line_out[line.length] = '\0';
  return line.length;
}
