#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/logger.h"
#include "recorder.h"
#include "report.h"
#include "stream_unit_tests.h"

/**
 * The room for a line and one letter more, so that a line that is too long shows.
 */
#define BLOCK_SIZE (LOGGER_LINE_SIZE + 2)

/**
 * The names of a level in the two forms, by its number.
 */
static const char *const names[][2] = {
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
 * Write a time that is always the same.
 *
 * @param char *text
 *   Gets the time.
 * @param size_t size
 *   The room.
 *
 * @return int
 *   0, or 1 when it can't be written.
 */
static int write_fixed_time(char *text, size_t size) {
  int length = snprintf(text, size, "2026-12-22 21:05:12");
  return length != 19;
}

/**
 * Write a time with a tab in it.
 *
 * @param char *text
 *   Gets the time.
 * @param size_t size
 *   The room.
 *
 * @return int
 *   0, or 1 when it can't be written.
 */
static int write_time_with_tab(char *text, size_t size) {
  int length = snprintf(text, size, "21:05\t12");
  return length != 8;
}

/**
 * Fail, and leave something in the block.
 *
 * @param char *text
 *   Gets something that isn't a time.
 * @param size_t size
 *   The room.
 *
 * @return int
 *   1.
 */
static int fail_time(char *text, size_t size) {
  memset(text, 'x', size);
  return 1;
}

/**
 * Write no time, and say that all went well.
 *
 * @param char *text
 *   Not used.
 * @param size_t size
 *   Not used.
 *
 * @return int
 *   0.
 */
static int write_no_time(char *text, size_t size) {
  (void)text;
  (void)size;
  return 0;
}

/**
 * Fill the whole block, and leave no zero at its end.
 *
 * @param char *text
 *   Gets the letters.
 * @param size_t size
 *   The room.
 *
 * @return int
 *   0, or 1 when the room isn't the one that the header names.
 */
static int fill_time(char *text, size_t size) {
  memset(text, '9', size);
  return size != LOGGER_TIME_SIZE;
}

/**
 * Write a message to an empty file, and compare all that is in it then.
 *
 * @param struct logger_stream target
 *   The form and the time. The stream is set here.
 * @param const struct logger_message *message
 *   The message.
 * @param const char *expected
 *   The line, with its line feed.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   0 when the line is right; otherwise 1.
 */
static int check_line(struct logger_stream target, const struct logger_message *message, const char *expected, const char *name) {
  target.stream = tmpfile();
  if (target.stream == NULL) {
    return report_check("logger_write_to_stream()", 0, "a file for a line");
  }
  char line[BLOCK_SIZE] = "";
  int status = logger_write_to_stream(message, &target);
  rewind(target.stream);
  size_t length = fread(line, 1, sizeof(line), target.stream);
  fclose(target.stream);
  size_t expected_length = strlen(expected);
  int is_right = status == 0 && length == expected_length && memcmp(line, expected, length) == 0;
  return report_check("logger_write_to_stream()", is_right, name);
}

/**
 * Write a message for each level, in both forms, with a time and without.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_forms(void) {
  const struct logger_stream short_form = {NULL, LOGGER_SHORT, write_fixed_time};
  const struct logger_stream long_form = {NULL, LOGGER_LONG, write_fixed_time};
  const struct logger_stream form_without_time = {NULL, LOGGER_LONG, NULL};
  int failure_count = 0;
  for (int level = 0; level < 8; level++) {
    const struct logger_message message = {(enum logger_level)level, "calibrate", "only 180 of 200 runs finished.", 0};

    // Each line has less than 100 bytes, so it fits.
    char expected[BLOCK_SIZE];
    (void)snprintf(expected, sizeof(expected), "%s: only 180 of 200 runs finished.\n", names[level][0]);
    failure_count += check_line(short_form, &message, expected, "the short form");
    (void)snprintf(expected, sizeof(expected), "2026-12-22 21:05:12 %s calibrate: only 180 of 200 runs finished.\n", names[level][1]);
    failure_count += check_line(long_form, &message, expected, "the long form");
    (void)snprintf(expected, sizeof(expected), "%s calibrate: only 180 of 200 runs finished.\n", names[level][1]);
    failure_count += check_line(form_without_time, &message, expected, "the long form without a time");
  }
  return failure_count;
}

/**
 * Write a message with each odd function for the time.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_times(void) {
  const struct logger_message message = {LOGGER_INFO, "tests", "a text", 0};
  const struct logger_stream failing = {NULL, LOGGER_LONG, fail_time};
  const struct logger_stream empty = {NULL, LOGGER_LONG, write_no_time};
  const struct logger_stream with_tab = {NULL, LOGGER_LONG, write_time_with_tab};
  const struct logger_stream endless = {NULL, LOGGER_LONG, fill_time};
  int failure_count = check_line(failing, &message, "INFO tests: a text\n", "a time that fails is left out");
  failure_count += check_line(empty, &message, "INFO tests: a text\n", "an empty time is left out");
  failure_count += check_line(with_tab, &message, "21:05 12 INFO tests: a text\n", "a tab in the time becomes a space");

  // 63 letters are left of 64: the last byte ends the text. The line has 83 bytes.
  char expected[BLOCK_SIZE];
  (void)snprintf(expected, sizeof(expected), "%.63s INFO tests: a text\n", "999999999999999999999999999999999999999999999999999999999999999999");
  failure_count += check_line(endless, &message, expected, "a time without an end gets one");
  return failure_count;
}

/**
 * Write a text with every byte except 0, and one in the source.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_control_characters(void) {
  char text[256] = "";
  char expected[BLOCK_SIZE] = "INFO a b: ";
  size_t start = strlen(expected);
  for (size_t i = 0; i < 255; i++) {
    int number = (int)i + 1;
    text[i] = (char)number;
    expected[start + i] = (char)number;
    if (number < 32 || number == 127) {
      expected[start + i] = ' ';
    }
  }
  expected[start + 255] = '\n';
  const struct logger_message message = {LOGGER_INFO, "a\nb", text, 0};
  const struct logger_stream target = {NULL, LOGGER_LONG, NULL};
  return check_line(target, &message, expected, "33 control characters become spaces, and all others stay");
}

/**
 * Write a text of many letters, and compare the line.
 *
 * @param int letter_count
 *   How many letters the text has.
 * @param int is_cut_off
 *   1 when the message says that its text was cut off; otherwise 0.
 * @param int left_count
 *   How many of them have to stand in the line.
 * @param const char *end
 *   What has to follow them.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   0 when the line is right; otherwise 1.
 */
static int check_long_text(int letter_count, int is_cut_off, int left_count, const char *end, const char *name) {
  char text[2 * LOGGER_LINE_SIZE];

  // No expected line is longer than LOGGER_LINE_SIZE, so it fits.
  char expected[2 * LOGGER_LINE_SIZE];
  memset(text, 'x', sizeof(text));
  text[letter_count] = '\0';
  (void)snprintf(expected, sizeof(expected), "Warning: %.*s%s\n", left_count, text, end);
  const struct logger_message message = {LOGGER_WARNING, "tests", text, is_cut_off};
  const struct logger_stream target = {NULL, LOGGER_SHORT, NULL};
  return check_line(target, &message, expected, name);
}

/**
 * Write lines around the limit of 1,024 bytes, and texts that were cut off.
 * "Warning: " has 9 letters, " [cut off]" has 10, and the line feed is one more.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_lengths(void) {
  int failure_count = check_long_text(1013, 0, 1013, "", "a line of 1023 bytes is whole");
  failure_count += check_long_text(1014, 0, 1014, "", "a line of 1024 bytes is whole");
  failure_count += check_long_text(1015, 0, 1004, " [cut off]", "a line of 1025 bytes is cut to 1024");
  failure_count += check_long_text(2000, 0, 1004, " [cut off]", "a line of 2010 bytes is cut to 1024");
  failure_count += check_long_text(20, 1, 20, " [cut off]", "a text that the caller cut off says so");
  failure_count += check_long_text(1004, 1, 1004, " [cut off]", "the mark fits exactly");
  failure_count += check_long_text(1005, 1, 1004, " [cut off]", "the mark takes the place of the last letter");
  failure_count += check_long_text(0, 0, 0, "", "an empty text");

  // A source that takes the whole line, which has 1,024 bytes then.
  char source[2 * LOGGER_LINE_SIZE];
  char expected[2 * LOGGER_LINE_SIZE];
  memset(source, 'y', sizeof(source));
  source[sizeof(source) - 1] = '\0';
  (void)snprintf(expected, sizeof(expected), "INFO %.1008s [cut off]\n", source);
  const struct logger_message message = {LOGGER_INFO, source, "a text", 0};
  const struct logger_stream target = {NULL, LOGGER_LONG, NULL};
  failure_count += check_line(target, &message, expected, "a source that is too long is cut off");
  return failure_count;
}

/**
 * Hand over a message or a stream that isn't right, and see that nothing is
 * written.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_refused(void) {
  FILE *stream = tmpfile();
  if (stream == NULL) {
    return report_check("logger_write_to_stream()", 0, "a file for no line");
  }
  const struct logger_message message = {LOGGER_INFO, "tests", "a text", 0};
  const struct logger_message above = {(enum logger_level)8, "tests", "a text", 0};
  const struct logger_message below = {(enum logger_level)-1, "tests", "a text", 0};
  const struct logger_message without_source = {LOGGER_INFO, NULL, "a text", 0};
  const struct logger_message without_text = {LOGGER_INFO, "tests", NULL, 0};
  struct logger_stream target = {stream, LOGGER_LONG, NULL};
  struct logger_stream without_stream = {NULL, LOGGER_LONG, NULL};
  struct logger_stream unknown_form = {stream, (enum logger_form)2, NULL};
  int status = logger_write_to_stream(NULL, &target);
  int failure_count = report_check("logger_write_to_stream()", status == 1, "no message is refused");
  status = logger_write_to_stream(&message, NULL);
  failure_count += report_check("logger_write_to_stream()", status == 1, "no context is refused");
  status = logger_write_to_stream(&message, &without_stream);
  failure_count += report_check("logger_write_to_stream()", status == 1, "no stream is refused");
  status = logger_write_to_stream(&message, &unknown_form);
  failure_count += report_check("logger_write_to_stream()", status == 1, "an unknown form is refused");
  status = logger_write_to_stream(&above, &target);
  failure_count += report_check("logger_write_to_stream()", status == 1, "a level above the last one is refused");
  status = logger_write_to_stream(&below, &target);
  failure_count += report_check("logger_write_to_stream()", status == 1, "a level below the first one is refused");
  status = logger_write_to_stream(&without_source, &target);
  failure_count += report_check("logger_write_to_stream()", status == 1, "no source is refused");
  status = logger_write_to_stream(&without_text, &target);
  failure_count += report_check("logger_write_to_stream()", status == 1, "no text is refused");
  long size = ftell(stream);
  fclose(stream);
  failure_count += report_check("logger_write_to_stream()", size == 0, "nothing is written for them");
  return failure_count;
}

/**
 * Log 100 messages to a disk that is full, and to a second destination.
 *
 * @param int mode
 *   How the stream is buffered: _IOFBF, where only fflush() can fail, or _IONBF,
 *   where fwrite() fails.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_full_disk(int mode, const char *name) {
  struct logger_stream target = {NULL, LOGGER_LONG, write_fixed_time};
  struct recorder recorder = {.answer = 0};
  struct logger_destination full = {logger_write_to_stream, &target, LOGGER_INFO};
  struct logger_destination second = {record_message, &recorder, LOGGER_INFO};
  target.stream = fopen("/dev/full", "w");
  if (target.stream == NULL) {
    return report_check(name, 0, "/dev/full is there");
  }
  int buffer_status = setvbuf(target.stream, NULL, mode, BUFSIZ);
  int add_status = logger_add(&second);
  add_status += logger_add(&full);
  size_t lost_before = logger_lost_count();
  int wrong_count = 0;
  for (int i = 0; i < 100; i++) {
    errno = EACCES;
    logger_log(LOGGER_INFO, "tests", "a text", 6);
    if (errno != EACCES) {
      wrong_count++;
    }
  }
  size_t lost_count = logger_lost_count() - lost_before;
  logger_remove(&second);
  logger_remove(&full);
  fclose(target.stream);
  int failure_count = report_check(name, buffer_status == 0 && add_status == 0, "the destinations are added");
  failure_count += report_check(name, lost_count == 100, "each of 100 messages counts as lost");
  failure_count += report_check(name, recorder.message_count == 100, "the second destination gets all of them");
  failure_count += report_check(name, wrong_count == 0, "errno is as it was before");
  return failure_count;
}

/**
 * Let a stream fail, and then work again. Its mark for an error stays set, and
 * must not make the later messages count as lost.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_old_error(void) {
  const struct logger_message message = {LOGGER_INFO, "tests", "a text", 0};
  struct logger_stream target = {NULL, LOGGER_LONG, NULL};
  target.stream = fopen("/dev/null", "w");
  if (target.stream == NULL) {
    return report_check("an old error", 0, "/dev/null is there");
  }

  // Reading from a stream that can only write fails, and sets the mark.
  int letter = fgetc(target.stream);
  int has_error = ferror(target.stream);
  int status = logger_write_to_stream(&message, &target);
  fclose(target.stream);
  return report_check("an old error", letter == EOF && has_error != 0 && status == 0, "a message after it isn't lost");
}

/** {@inheritdoc} */
int run_stream_unit_tests(void) {
  int failure_count = test_forms();
  failure_count += test_times();
  failure_count += test_control_characters();
  failure_count += test_lengths();
  failure_count += test_refused();
  failure_count += test_full_disk(_IOFBF, "a full disk, and a stream with a buffer");
  failure_count += test_full_disk(_IONBF, "a full disk, and a stream without one");
  failure_count += test_old_error();
  if (failure_count > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
