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
 * Add a text to a line, as far as there is room.
 *
 * Each control character becomes a space. Otherwise a line feed would make a
 * second message, and a name from a file could clear the screen.
 *
 * @param struct line *line
 *   The line.
 * @param const char *text
 *   The text.
 */
static void append(struct line *line, const char *text) {
  for (size_t i = 0; text[i] != '\0'; i++) {
    if (line->length == LINE_LIMIT) {
      line->is_cut_off = 1;
      return;
    }

    // By its number: iscntrl() gives another answer in another language.
    unsigned char letter = (unsigned char)text[i];
    if (letter < 32 || letter == 127) {
      letter = ' ';
    }
    line->text[line->length] = (char)letter;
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
static void append_time(struct line *line, logger_time_function write_time) {
  char text[LOGGER_TIME_SIZE] = "";
  if (write_time == NULL) {
    return;
  }
  int status = write_time(text, sizeof(text));

  // strftime() leaves a text without its end when the time doesn't fit.
  text[sizeof(text) - 1] = '\0';
  if (status != 0 || text[0] == '\0') {
    return;
  }
  append(line, text);
  append(line, " ");
}

/**
 * End a line: with the mark when a part is missing, and with a line feed.
 *
 * @param struct line *line
 *   The line.
 */
static void end_line(struct line *line) {
  size_t mark_length = sizeof(cut_mark) - 1;
  if (line->is_cut_off == 1) {
    if (line->length > LINE_LIMIT - mark_length) {
      line->length = LINE_LIMIT - mark_length;
    }
    memcpy(line->text + line->length, cut_mark, mark_length);
    line->length += mark_length;
  }
  line->text[line->length] = '\n';
  line->length++;
}

/** {@inheritdoc} */
int logger_write_to_stream(const struct logger_message *message, void *context) {
  const struct logger_stream *target = context;
  if (message == NULL || target == NULL || target->stream == NULL) {
    return 1;
  }
  size_t level = (size_t)message->level;
  if (level >= LEVEL_COUNT || message->source == NULL || message->text == NULL) {
    return 1;
  }

  struct line line = {.length = 0, .is_cut_off = message->is_cut_off};
  if (target->form == LOGGER_LONG) {
    append_time(&line, target->write_time);
    append(&line, level_names[level].long_name);
    append(&line, " ");
    append(&line, message->source);
  } else if (target->form == LOGGER_SHORT) {
    append(&line, level_names[level].short_name);
  } else {
    return 1;
  }
  append(&line, ": ");
  append(&line, message->text);
  end_line(&line);

  // One call for the whole line: C locks the stream for it, so the lines of two
  // threads never mix. ferror() would still tell of an error from long ago.
  size_t written_count = fwrite(line.text, 1, line.length, target->stream);
  int flush_status = fflush(target->stream);
  if (written_count != line.length || flush_status != 0) {
    return 1;
  }
  return 0;
}
