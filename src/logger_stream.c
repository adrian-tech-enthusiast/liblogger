/**
 * @file logger_stream.c
 * @brief The destination that writes each message to a stream, as one line.
 */

#include <string.h>
#include "../include/logger.h"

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
  {"Emergency", "EMERGENCY"},
  {"Alert", "ALERT"},
  {"Critical", "CRITICAL"},
  {"Error", "ERROR"},
  {"Warning", "WARNING"},
  {"Notice", "NOTICE"},
  {"Info", "INFO"},
  {"Debug", "DEBUG"},
};

/**
 * How many levels there are.
 */
#define LEVEL_COUNT (sizeof(level_names) / sizeof(level_names[0]))

/**
 * A line that is being built.
 */
struct line {

  /**
   * The letters so far, without a zero at the end.
   *
   * @var char text[LOGGER_LINE_SIZE].
   */
  char text[LOGGER_LINE_SIZE];

  /**
   * How many there are.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * 1 when a part of the text is missing; otherwise 0.
   *
   * @var int is_cut_off.
   */
  int is_cut_off;
};

/**
 * Give the letter that a line gets for a letter of a text: a space for a control
 * character. Otherwise a line feed would make a second message, and a name from a
 * file could clear the screen.
 *
 * @param char letter
 *   The letter of the text.
 *
 * @return char
 *   The letter for the line.
 */
static char printable_letter(char letter) {
  // By its number: iscntrl() gives another answer in another language.
  unsigned char number = (unsigned char)letter;
  if (number < 32 || number == 127) {
    return ' ';
  }
  return letter;
}

/**
 * Add a text to a line, as far as there is room.
 *
 * @param struct line *line
 *   The line.
 * @param const char *text
 *   The text.
 */
static void line_add_text(struct line *line, const char *text) {
  for (size_t i = 0; text[i] != '\0'; i++) {
    if (line->length == LINE_LIMIT) {
      line->is_cut_off = 1;
      return;
    }
    line->text[line->length] = printable_letter(text[i]);
    line->length++;
  }
}

/**
 * Add the time and a space to a line, when there is a time.
 *
 * @param struct line *line
 *   The line.
 * @param logger_time_function write_time
 *   The function that knows the time, or NULL.
 */
static void line_add_time(struct line *line, logger_time_function write_time) {
  if (write_time == NULL) {
    return;
  }
  char text[LOGGER_TIME_SIZE] = "";
  int status = write_time(text, sizeof(text));

  // strftime() leaves a text without its end when the time doesn't fit.
  text[sizeof(text) - 1] = '\0';
  if (status != 0 || text[0] == '\0') {
    return;
  }
  line_add_text(line, text);
  line_add_text(line, " ");
}

/**
 * Add what stands before the text in the long form: the time, the level and the
 * source.
 *
 * @param struct line *line
 *   The line, empty.
 * @param const struct logger_message *message
 *   The message.
 * @param logger_time_function write_time
 *   The function that knows the time, or NULL.
 */
static void line_add_long_start(struct line *line, const struct logger_message *message, logger_time_function write_time) {
  line_add_time(line, write_time);
  line_add_text(line, level_names[message->level].long_name);
  line_add_text(line, " ");
  line_add_text(line, message->source);
}

/**
 * Add a message to a line, in the form of the stream.
 *
 * @param struct line *line
 *   The line, empty.
 * @param const struct logger_message *message
 *   The message.
 * @param const struct logger_stream *target
 *   The stream.
 */
static void line_add_message(struct line *line, const struct logger_message *message, const struct logger_stream *target) {
  if (target->form == LOGGER_LONG) {
    line_add_long_start(line, message, target->write_time);
  } else {
    line_add_text(line, level_names[message->level].short_name);
  }
  line_add_text(line, ": ");
  line_add_text(line, message->text);
}

/**
 * Add the mark that a part of the text is missing. It takes the place of the last
 * letters when the line is full.
 *
 * @param struct line *line
 *   The line.
 */
static void line_add_cut_mark(struct line *line) {
  size_t mark_length = sizeof(cut_mark) - 1;
  size_t last_start = LINE_LIMIT - mark_length;
  if (line->length > last_start) {
    line->length = last_start;
  }
  memcpy(&line->text[line->length], cut_mark, mark_length);
  line->length += mark_length;
}

/**
 * End a line with its line feed, and with the mark before it when a part of the
 * text is missing.
 *
 * @param struct line *line
 *   The line.
 */
static void line_end(struct line *line) {
  if (line->is_cut_off == 1) {
    line_add_cut_mark(line);
  }
  line->text[line->length] = '\n';
  line->length++;
}

/**
 * Write a line to a stream, and flush it.
 *
 * @param const struct line *line
 *   The line, with its line feed.
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 when it is written; 1 when it is lost.
 */
static int line_write(const struct line *line, FILE *stream) {
  // One call for the whole line: C locks the stream for it, so the lines of two
  // threads never mix. ferror() would still tell of an error from long ago.
  size_t written_count = fwrite(line->text, 1, line->length, stream);
  int flush_status = fflush(stream);
  if (written_count != line->length || flush_status != 0) {
    return 1;
  }
  return 0;
}

/**
 * Tell whether a message has all that a line needs.
 *
 * @param const struct logger_message *message
 *   The message, or NULL.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int message_is_valid(const struct logger_message *message) {
  if (message == NULL || message->source == NULL || message->text == NULL) {
    return 0;
  }
  return (size_t)message->level < LEVEL_COUNT;
}

/**
 * Tell whether a line can be written to a stream: it is there, and its form is one
 * of the two.
 *
 * @param const struct logger_stream *target
 *   The stream, or NULL.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
static int logger_stream_is_valid(const struct logger_stream *target) {
  if (target == NULL || target->stream == NULL) {
    return 0;
  }
  return target->form == LOGGER_SHORT || target->form == LOGGER_LONG;
}

/** {@inheritdoc} */
int logger_write_to_stream(const struct logger_message *message, void *context) {
  const struct logger_stream *target = context;
  if (!message_is_valid(message) || !logger_stream_is_valid(target)) {
    return 1;
  }
  struct line line = {.length = 0, .is_cut_off = message->is_cut_off};
  line_add_message(&line, message, target);
  line_end(&line);
  return line_write(&line, target->stream);
}
