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
 * The most bytes of a letter that can stand at the end of a line without the rest:
 * a letter of UTF-8 has up to four.
 */
#define LONGEST_LETTER_PART 3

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
 * Add a text to a line, as far as there is room.
 *
 * @param struct logger_line *line
 *   The line.
 * @param const char *text
 *   The text.
 */
static void line_add_text(struct logger_line *line, const char *text) {
  size_t length = strlen(text);
  size_t room = LINE_LIMIT - line->length;
  if (length > room) {
    length = room;
    line->is_cut_off = true;
  }
  memcpy(&line->text[line->length], text, length);
  line->length += length;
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
 * Tell whether a control character of two bytes stands at a place: UTF-8 writes
 * U+0080 to U+009F as c2 80 to c2 9f. A terminal can take them as a command.
 *
 * @param const struct logger_line *line
 *   The line.
 * @param size_t place
 *   The place of the first byte.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool line_has_two_byte_control(const struct logger_line *line, size_t place) {
  if (place + 1 >= line->length) {
    return false;
  }
  unsigned char first = (unsigned char)line->text[place];
  unsigned char second = (unsigned char)line->text[place + 1];
  return first == 0xc2 && second >= 0x80 && second <= 0x9f;
}

/**
 * Replace each byte of a control character with a space. Otherwise a line feed
 * would make a second message, and a name from a file could clear the screen.
 *
 * @param struct logger_line *line
 *   The line.
 */
static void line_replace_controls(struct logger_line *line) {
  for (size_t i = 0; i < line->length; i++) {
    // By its number: iscntrl() gives another answer in another language.
    unsigned char byte = (unsigned char)line->text[i];
    if (byte < 0x20 || byte == 0x7f) {
      line->text[i] = ' ';
    } else if (line_has_two_byte_control(line, i)) {
      line->text[i] = ' ';
      line->text[i + 1] = ' ';
    } else {
      // It is a part of a letter, and stays.
    }
  }
}

/**
 * Give the number of bytes that a letter of UTF-8 has.
 *
 * @see https://www.rfc-editor.org/rfc/rfc3629
 *   UTF-8, a transformation format of ISO 10646 (2003), section 3.
 *
 * @param unsigned char first_byte
 *   Its first byte.
 *
 * @return size_t
 *   1 to 4. 1 also for 80 to bf, which only stand behind a first byte. No letter begins with
 *   c0, c1 or f5 to ff either: they get the number of the bytes beside them, 2 or 4.
 */
static size_t letter_size(unsigned char first_byte) {
  if (first_byte >= 0xf0) {
    return 4;
  }
  if (first_byte >= 0xe0) {
    return 3;
  }
  if (first_byte >= 0xc0) {
    return 2;
  }
  return 1;
}

/**
 * Give a byte from the end of a line.
 *
 * @param const struct logger_line *line
 *   The line.
 * @param size_t distance
 *   1 for the last byte, 2 for the one before it. A line has the name of its level, so
 *   there are always more than LONGEST_LETTER_PART.
 *
 * @return unsigned char
 *   The byte.
 */
static unsigned char line_byte_from_end(const struct logger_line *line, size_t distance) {
  return (unsigned char)line->text[line->length - distance];
}

/**
 * Count the bytes from the first byte of the last letter to the end of a line, but
 * no more than LONGEST_LETTER_PART.
 *
 * @param const struct logger_line *line
 *   The line.
 *
 * @return size_t
 *   Their number, from 1.
 */
static size_t line_last_letter_length(const struct logger_line *line) {
  size_t length = 1;
  unsigned char byte = line_byte_from_end(line, length);

  // The later bytes of a letter are 80 to bf.
  while (length < LONGEST_LETTER_PART && byte >= 0x80 && byte <= 0xbf) {
    length++;
    byte = line_byte_from_end(line, length);
  }
  return length;
}

/**
 * Remove the last letter of a line when some of its bytes are missing.
 *
 * @param struct logger_line *line
 *   The line.
 */
static void line_remove_letter_part(struct logger_line *line) {
  size_t length = line_last_letter_length(line);
  unsigned char first_byte = line_byte_from_end(line, length);
  if (letter_size(first_byte) > length) {
    line->length -= length;
  }
}

/**
 * Add the mark that a part of the text is missing. It takes the place of the last
 * letters when the line is full. The caller's snprintf() can have cut a letter too.
 *
 * @param struct logger_line *line
 *   The line.
 */
static void line_add_cut_mark(struct logger_line *line) {
  size_t mark_length = sizeof(cut_mark) - 1;
  size_t last_start = LINE_LIMIT - mark_length;
  if (line->length > last_start) {
    line->length = last_start;
  }
  line_remove_letter_part(line);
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
  line_replace_controls(line_out);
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
  line_out[0] = '\0';
  if (size <= LOGGER_LINE_SIZE || !message_is_whole(message) || !logger_internal_is_form(form)) {
    return 0;
  }
  struct logger_line line;
  logger_internal_build_line(&line, message, form, true);
  memcpy(line_out, line.text, line.length);
  line_out[line.length] = '\0';
  return line.length;
}
