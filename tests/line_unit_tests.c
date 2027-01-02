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
 * @file line_unit_tests.c
 * @brief The tests of a line: its two forms, its time, control characters, cuts, and wrong calls.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "../include/logger.h"
#include "line_unit_tests.h"

/**
 * The room for a line and one letter more, so that a line that is too long shows.
 */
#define BLOCK_SIZE (LOGGER_LINE_SIZE + 2)

/**
 * How many control characters stand at the start of a long text.
 */
#define CONTROL_COUNT 10

/**
 * How many letters fill a line behind "Info: " and a space for each control character.
 */
#define LETTER_COUNT (LOGGER_LINE_SIZE - 7 - CONTROL_COUNT)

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
 * @param char *text_out
 *   Gets the time.
 * @param size_t size
 *   The room.
 *
 * @return bool
 *   true, or false when it can't be written.
 */
static bool write_fixed_time(char *text_out, size_t size) {
  int length = snprintf(text_out, size, "2026-12-22 21:05:12");
  return length == 19;
}

/**
 * Write a time with a tab in it.
 *
 * @param char *text_out
 *   Gets the time.
 * @param size_t size
 *   The room.
 *
 * @return bool
 *   true, or false when it can't be written.
 */
static bool write_time_with_tab(char *text_out, size_t size) {
  int length = snprintf(text_out, size, "21:05\t12");
  return length == 8;
}

/**
 * Fail, and leave something in the block.
 *
 * @param char *text_out
 *   Gets something that isn't a time.
 * @param size_t size
 *   The room.
 *
 * @return bool
 *   false.
 */
static bool fail_time(char *text_out, size_t size) {
  memset(text_out, 'x', size);
  return false;
}

/**
 * Write no time, and say that all went well.
 *
 * @param char *text_out
 *   Not used.
 * @param size_t size
 *   Not used.
 *
 * @return bool
 *   true.
 */
static bool write_no_time(char *text_out, size_t size) {
  (void)text_out;
  (void)size;
  return true;
}

/**
 * Fill the whole block, and leave no zero at its end.
 *
 * @param char *text_out
 *   Gets the letters.
 * @param size_t size
 *   The room.
 *
 * @return bool
 *   true, or false when the room isn't the one that the header names.
 */
static bool fill_time(char *text_out, size_t size) {
  memset(text_out, '9', size);
  return size == LOGGER_TIME_SIZE;
}

/**
 * Write a time only into a block whose bytes are all 0, as the header promises.
 *
 * @param char *text_out
 *   Gets the time.
 * @param size_t size
 *   The room.
 *
 * @return bool
 *   true, or false when a byte isn't 0, or when the time can't be written.
 */
static bool write_time_over_zeros(char *text_out, size_t size) {
  for (size_t i = 0; i < size; i++) {
    if (text_out[i] != '\0') {
      return false;
    }
  }
  return write_fixed_time(text_out, size);
}

/**
 * What a line looks like, and where its time comes from.
 */
struct line_form {

  /**
   * The form.
   *
   * @var enum logger_form form.
   */
  enum logger_form form;

  /**
   * The function for the time, or NULL.
   *
   * @var logger_time_function write_time.
   */
  logger_time_function write_time;
};

/**
 * Write a message as a line, and compare it.
 *
 * @param struct line_form target
 *   The form and the time.
 * @param const struct logger_message *message
 *   The message.
 * @param const char *expected
 *   The line, with its line feed.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_line(struct line_form target, const struct logger_message *message, const char *expected, const char *name) {
  char line[BLOCK_SIZE];

  // No byte is zero before, but for the last one, which no line reaches.
  memset(line, 'x', sizeof(line));
  line[BLOCK_SIZE - 1] = '\0';
  logger_set_time(target.write_time);
  size_t length = logger_write_line(message, target.form, line, sizeof(line));
  logger_set_time(NULL);
  size_t expected_length = strlen(expected);
  size_t failure_count = unit_test_report("the number of bytes", name, length == expected_length);
  return failure_count + unit_test_text(name, line, expected);
}

/**
 * Write a message of one level in both forms, with a time and without.
 *
 * @param int level
 *   The number of the level.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_forms(int level) {
  const struct line_form short_form = {LOGGER_SHORT, write_fixed_time};
  const struct line_form long_form = {LOGGER_LONG, write_fixed_time};
  const struct line_form form_without_time = {LOGGER_LONG, NULL};
  const struct logger_message message = {(enum logger_level)level, "calibrate", "only 180 of 200 runs finished.", false};

  // Each line has less than 100 bytes and each name less than 60, so they fit.
  char expected[BLOCK_SIZE];
  char name[80];
  (void)snprintf(expected, sizeof(expected), "%s: only 180 of 200 runs finished.\n", names[level][0]);
  (void)snprintf(name, sizeof(name), "the short form of level %d", level);
  size_t failure_count = check_line(short_form, &message, expected, name);
  (void)snprintf(expected, sizeof(expected), "2026-12-22 21:05:12 %s calibrate: only 180 of 200 runs finished.\n", names[level][1]);
  (void)snprintf(name, sizeof(name), "the long form of level %d", level);
  failure_count += check_line(long_form, &message, expected, name);
  (void)snprintf(expected, sizeof(expected), "%s calibrate: only 180 of 200 runs finished.\n", names[level][1]);
  (void)snprintf(name, sizeof(name), "the long form of level %d without a time", level);
  return failure_count + check_line(form_without_time, &message, expected, name);
}

/**
 * Write a message for each level.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_forms(void) {
  size_t failure_count = 0;
  for (int level = 0; level < 8; level++) {
    failure_count += check_forms(level);
  }
  return failure_count;
}

/**
 * Write a message with each odd function for the time.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_times(void) {
  const struct logger_message message = {LOGGER_INFO, "tests", "a text", false};
  const struct line_form failing = {LOGGER_LONG, fail_time};
  const struct line_form empty = {LOGGER_LONG, write_no_time};
  const struct line_form with_tab = {LOGGER_LONG, write_time_with_tab};
  const struct line_form endless = {LOGGER_LONG, fill_time};
  size_t failure_count = check_line(failing, &message, "INFO tests: a text\n", "a time that fails is left out");
  failure_count += check_line(empty, &message, "INFO tests: a text\n", "an empty time is left out");
  failure_count += check_line(with_tab, &message, "21:05 12 INFO tests: a text\n", "a tab in the time becomes a space");

  // 63 letters are left of 64: the last byte ends the text. The line has 83 bytes.
  char expected[BLOCK_SIZE];
  (void)snprintf(expected, sizeof(expected), "%.63s INFO tests: a text\n", "999999999999999999999999999999999999999999999999999999999999999999");
  failure_count += check_line(endless, &message, expected, "a time without an end gets one");

  // The last time has left its letters where the next one gets its room.
  const struct line_form over_zeros = {.form = LOGGER_LONG, .write_time = write_time_over_zeros};
  return failure_count + check_line(over_zeros, &message, "2026-12-22 21:05:12 INFO tests: a text\n", "the room of a time holds only zeros before");
}

/**
 * Write a text with every byte except 0, and one in the source.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_control_characters(void) {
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
  const struct logger_message message = {LOGGER_INFO, "a\nb", text, false};
  const struct line_form target = {LOGGER_LONG, NULL};
  return check_line(target, &message, expected, "33 control characters become spaces, and all others stay");
}

/**
 * Write the control characters that have two bytes, and their neighbors.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_two_byte_controls(void) {
  const struct line_form target = {LOGGER_SHORT, NULL};
  const struct logger_message controls = {LOGGER_INFO, "tests", "a\xc2\x80""b\xc2\x9b""c\xc2\x9f", false};
  size_t failure_count = check_line(target, &controls, "Info: a b c \n", "U+0080, U+009B and U+009F become one space each, also at the end");
  const struct logger_message neighbors = {LOGGER_INFO, "tests", "\xc2\xa0\xc3\x80\xc3\x9b\xe2\x82\x80\xc2 \xc2", false};
  return failure_count + check_line(target, &neighbors, "Info: \xc2\xa0\xc3\x80\xc3\x9b\xe2\x82\x80\xc2 \xc2\n", "letters with the same bytes stay, and half a letter too");
}

/**
 * Write lines that have more bytes than a line before their control characters of two bytes become
 * one space each: one that fits then, and one with a letter more.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_long_controls(void) {
  char text[2 * LOGGER_LINE_SIZE] = "";
  char expected[BLOCK_SIZE] = "Info: ";
  for (size_t i = 0; i < CONTROL_COUNT; i++) {
    memcpy(&text[2 * i], "\xc2\x85", 2);
    expected[6 + i] = ' ';
  }
  memset(&text[2 * CONTROL_COUNT], 'x', LETTER_COUNT);
  memset(&expected[6 + CONTROL_COUNT], 'x', LETTER_COUNT);
  expected[LOGGER_LINE_SIZE - 1] = '\n';
  const struct line_form target = {LOGGER_SHORT, NULL};
  const struct logger_message message = {LOGGER_INFO, "tests", text, false};
  size_t failure_count = check_line(target, &message, expected, "ten controls of two bytes, and a line that is full with one space for each");
  text[2 * CONTROL_COUNT + LETTER_COUNT] = 'x';
  memcpy(&expected[LOGGER_LINE_SIZE - 11], " [cut off]\n", 11);
  return failure_count + check_line(target, &message, expected, "ten controls of two bytes, and one letter too many");
}

/**
 * A text that is cut, and what is left of its end.
 */
struct cut_case {

  /**
   * What is checked.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The end of the text, up to the cut.
   *
   * @var const char *end.
   */
  const char *end;

  /**
   * What the line has of it.
   *
   * @var const char *expected_end.
   */
  const char *expected_end;
};

/**
 * The letters: e with an accent has two bytes, the sign of the euro three, and a
 * face four. After them, each length has a letter with the smallest and one with the
 * largest first byte that RFC 3629 allows, section 4.
 */
static const struct cut_case cut_cases[] = {
  {"one byte of two", "a\xc3", "a"},
  {"both bytes of two", "a\xc3\xa9", "a\xc3\xa9"},
  {"one byte of three", "a\xe2", "a"},
  {"two bytes of three", "a\xe2\x82", "a"},
  {"all bytes of three", "a\xe2\x82\xac", "a\xe2\x82\xac"},
  {"one byte of four", "a\xf0", "a"},
  {"two bytes of four", "a\xf0\x9f", "a"},
  {"three bytes of four", "a\xf0\x9f\x98", "a"},
  {"all bytes of four", "a\xf0\x9f\x98\x80", "a\xf0\x9f\x98\x80"},
  {"a part behind a whole letter", "\xc3\xa9\xc3", "\xc3\xa9"},
  {"bytes that aren't UTF-8", "a\xa9\xa9\xa9\xa9", "a\xa9\xa9\xa9\xa9"},
  {"a letter of one byte", "ab", "ab"},
  {"one byte of two, from c2", "a\xc2", "a"},
  {"both bytes of two, from c2", "a\xc2\xa9", "a\xc2\xa9"},
  {"one byte of two, from df", "a\xdf", "a"},
  {"both bytes of two, from df", "a\xdf\xbf", "a\xdf\xbf"},
  {"two bytes of three, from e0", "a\xe0\xa4", "a"},
  {"all bytes of three, from e0", "a\xe0\xa4\x85", "a\xe0\xa4\x85"},
  {"two bytes of three, from ef", "a\xef\xbf", "a"},
  {"all bytes of three, from ef", "a\xef\xbf\xbd", "a\xef\xbf\xbd"},
  {"three bytes of four, from f0", "a\xf0\x90\x80", "a"},
  {"all bytes of four, from f0", "a\xf0\x90\x80\x80", "a\xf0\x90\x80\x80"},
  {"three bytes of four, from f4", "a\xf4\x8f\xbf", "a"},
  {"all bytes of four, from f4", "a\xf4\x8f\xbf\xbf", "a\xf4\x8f\xbf\xbf"},
};

/**
 * Check a letter at the end of a text that the caller cut.
 *
 * @param const struct cut_case *test
 *   The letter.
 *
 * @return size_t
 *   0 when the line is right; otherwise 1.
 */
static size_t check_cut_by_caller(const struct cut_case *test) {
  const struct line_form target = {LOGGER_SHORT, NULL};
  const struct logger_message message = {LOGGER_WARNING, "tests", test->end, true};
  char expected[BLOCK_SIZE];
  (void)snprintf(expected, sizeof(expected), "Warning: %s [cut off]\n", test->expected_end);
  return check_line(target, &message, expected, test->name);
}

/**
 * The bytes of a text that stand before the mark in a full line, in the short form
 * of a warning: "Warning: " has 9, the mark 10, and the line feed is one more.
 */
#define KEPT_SIZE 1004

/**
 * Check a letter in the middle of a long text, where the line is cut.
 *
 * @param const struct cut_case *test
 *   The letter.
 *
 * @return size_t
 *   0 when the line is right; otherwise 1.
 */
static size_t check_cut_by_line(const struct cut_case *test) {
  char text[2 * LOGGER_LINE_SIZE];
  memset(text, 'x', sizeof(text));
  text[sizeof(text) - 1] = '\0';
  size_t end_length = strlen(test->end);
  memcpy(&text[KEPT_SIZE - end_length], test->end, end_length);

  char kept[KEPT_SIZE + 1];
  memset(kept, 'x', sizeof(kept));
  size_t kept_length = strlen(test->expected_end);
  memcpy(&kept[KEPT_SIZE - end_length], test->expected_end, kept_length + 1);
  char expected[BLOCK_SIZE];
  (void)snprintf(expected, sizeof(expected), "Warning: %s [cut off]\n", kept);

  const struct line_form target = {LOGGER_SHORT, NULL};
  const struct logger_message message = {LOGGER_WARNING, "tests", text, false};
  char name[80];
  (void)snprintf(name, sizeof(name), "%s, where a long line ends", test->name);
  return check_line(target, &message, expected, name);
}

/**
 * Cut letters of UTF-8 in each way.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_cut_letters(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cut_cases) / sizeof(cut_cases[0]); i++) {
    failure_count += check_cut_by_caller(&cut_cases[i]);
    failure_count += check_cut_by_line(&cut_cases[i]);
  }
  return failure_count;
}

/**
 * Write a text of many letters, and compare the line.
 *
 * @param int letter_count
 *   How many letters the text has.
 * @param bool is_cut_off
 *   true when the message says that its text was cut off; otherwise false.
 * @param int left_count
 *   How many of them have to stand in the line.
 * @param const char *end
 *   What has to follow them.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   0 when the line is right; otherwise 1.
 */
static size_t check_long_text(int letter_count, bool is_cut_off, int left_count, const char *end, const char *name) {
  char text[2 * LOGGER_LINE_SIZE];

  // No expected line is longer than LOGGER_LINE_SIZE, so it fits.
  char expected[2 * LOGGER_LINE_SIZE];
  memset(text, 'x', sizeof(text));
  text[letter_count] = '\0';
  (void)snprintf(expected, sizeof(expected), "Warning: %.*s%s\n", left_count, text, end);
  const struct logger_message message = {LOGGER_WARNING, "tests", text, is_cut_off};
  const struct line_form target = {LOGGER_SHORT, NULL};
  return check_line(target, &message, expected, name);
}

/**
 * Write lines around the limit of 1,024 bytes, and texts that were cut off.
 * "Warning: " has 9 letters, " [cut off]" has 10, and the line feed is one more.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_lengths(void) {
  size_t failure_count = check_long_text(1013, false, 1013, "", "a line of 1023 bytes is whole");
  failure_count += check_long_text(1014, false, 1014, "", "a line of 1024 bytes is whole");
  failure_count += check_long_text(1015, false, 1004, " [cut off]", "a line of 1025 bytes is cut to 1024");
  failure_count += check_long_text(2000, false, 1004, " [cut off]", "a line of 2010 bytes is cut to 1024");
  failure_count += check_long_text(20, true, 20, " [cut off]", "a text that the caller cut off says so");
  failure_count += check_long_text(1004, true, 1004, " [cut off]", "the mark fits exactly");
  failure_count += check_long_text(1005, true, 1004, " [cut off]", "the mark takes the place of the last letter");
  failure_count += check_long_text(0, false, 0, "", "an empty text");
  failure_count += check_long_text(0, true, 0, " [cut off]", "an empty text that the caller cut off");
  return failure_count;
}

/**
 * Write a source that takes the whole line, which has 1,024 bytes then.
 *
 * @return size_t
 *   0 when the line is right; otherwise 1.
 */
static size_t test_long_source(void) {
  char source[2 * LOGGER_LINE_SIZE];
  char expected[2 * LOGGER_LINE_SIZE];
  memset(source, 'y', sizeof(source));
  source[sizeof(source) - 1] = '\0';
  (void)snprintf(expected, sizeof(expected), "INFO %.1008s [cut off]\n", source);
  const struct logger_message message = {LOGGER_INFO, source, "a text", false};
  const struct line_form target = {LOGGER_LONG, NULL};
  return check_line(target, &message, expected, "a source that is too long is cut off");
}

/**
 * A call of logger_write_line() that is refused.
 */
struct refused_line {

  /**
   * What is wrong.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The message.
   *
   * @var struct logger_message message.
   */
  struct logger_message message;

  /**
   * The form.
   *
   * @var enum logger_form form.
   */
  enum logger_form form;

  /**
   * The size of the array.
   *
   * @var size_t size.
   */
  size_t size;
};

/**
 * Write lines with calls that are refused. Each differs in one thing from a right one, and leaves
 * an empty text.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_refused_lines(void) {
  static const struct refused_line cases[] = {
    {"an array without room for the zero byte of a long line", {LOGGER_INFO, "tests", "a text", false}, LOGGER_LONG, LOGGER_LINE_TEXT_SIZE - 1},
    {"a level below the first one has no line", {(enum logger_level)-1, "tests", "a text", false}, LOGGER_LONG, BLOCK_SIZE},
    {"a level above the last one has no line", {(enum logger_level)8, "tests", "a text", false}, LOGGER_LONG, BLOCK_SIZE},
    {"a message without a source has no line", {LOGGER_INFO, NULL, "a text", false}, LOGGER_LONG, BLOCK_SIZE},
    {"a message without a text has no line", {LOGGER_INFO, "tests", NULL, false}, LOGGER_LONG, BLOCK_SIZE},
    {"a form below the first one has no line", {LOGGER_INFO, "tests", "a text", false}, (enum logger_form)-1, BLOCK_SIZE},
    {"a form above the last one has no line", {LOGGER_INFO, "tests", "a text", false}, (enum logger_form)2, BLOCK_SIZE},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char line[BLOCK_SIZE] = "old";
    size_t length = logger_write_line(&cases[i].message, cases[i].form, line, cases[i].size);
    failure_count += unit_test_report("logger_write_line()", cases[i].name, length == 0 && line[0] == '\0');
  }
  return failure_count;
}

/**
 * Write lines without a message, without an array, and into arrays at the limit of the size.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_missing_places(void) {
  const struct logger_message message = {LOGGER_INFO, "tests", "a text", false};
  char line[LOGGER_LINE_TEXT_SIZE] = "old";
  size_t length = logger_write_line(NULL, LOGGER_LONG, line, sizeof(line));
  size_t failure_count = unit_test_report("logger_write_line()", "no message has no line", length == 0 && line[0] == '\0');
  length = logger_write_line(&message, LOGGER_LONG, NULL, sizeof(line));
  failure_count += unit_test_report("logger_write_line()", "no array gets nothing", length == 0);
  line[0] = 'o';
  length = logger_write_line(&message, LOGGER_LONG, line, 0);
  failure_count += unit_test_report("logger_write_line()", "an array without a byte gets nothing", length == 0 && line[0] == 'o');
  length = logger_write_line(&message, LOGGER_LONG, line, sizeof(line));
  failure_count += unit_test_report("logger_write_line()", "the smallest array that is allowed", length == 19);
  return failure_count + unit_test_text("the line in the smallest array", line, "INFO tests: a text\n");
}

/**
 * Write the longest line into the smallest array that is allowed: it fills the array.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_longest_line(void) {
  char text[2 * LOGGER_LINE_SIZE];
  memset(text, 'x', sizeof(text));
  text[sizeof(text) - 1] = '\0';
  const struct logger_message message = {LOGGER_INFO, "tests", text, false};
  char block[LOGGER_LINE_TEXT_SIZE + 1];
  memset(block, 'z', sizeof(block));
  size_t length = logger_write_line(&message, LOGGER_LONG, block, LOGGER_LINE_TEXT_SIZE);
  bool is_full = (length == LOGGER_LINE_TEXT_SIZE - 1 && block[length] == '\0');
  size_t failure_count = unit_test_report("logger_write_line()", "the longest line fills the smallest array", is_full);
  return failure_count + unit_test_report("logger_write_line()", "nothing is written behind the array", block[LOGGER_LINE_TEXT_SIZE] == 'z');
}

/**
 * Write a line into the memory of one of its texts.
 *
 * @param size_t text_start
 *   Where the text begins in the block.
 * @param size_t line_start
 *   Where the line begins in it.
 * @param bool is_source
 *   Whether the text is the source of the message, and not its text.
 * @param const char *name
 *   What the test is for.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_shared_text(size_t text_start, size_t line_start, bool is_source, const char *name) {
  char block[BLOCK_SIZE + 8];
  memset(block, 'x', sizeof(block));
  memcpy(&block[text_start], "seven ducks", sizeof("seven ducks"));
  struct logger_message message = {LOGGER_INFO, "tests", &block[text_start], false};
  const char *expected = "INFO tests: seven ducks\n";
  if (is_source) {
    message = (struct logger_message){LOGGER_INFO, &block[text_start], "a text", false};
    expected = "INFO seven ducks: a text\n";
  }
  size_t length = logger_write_line(&message, LOGGER_LONG, &block[line_start], LOGGER_LINE_TEXT_SIZE);
  size_t expected_length = strlen(expected);
  bool is_right = (length == expected_length && strcmp(&block[line_start], expected) == 0);
  return unit_test_report("logger_write_line()", name, is_right);
}

/**
 * Write lines into the memory of the message's text, and of its source.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_shared_texts(void) {
  size_t failure_count = check_shared_text(0, 0, false, "a line in the place of its text");
  failure_count += check_shared_text(0, 4, false, "a line that begins inside of its text");
  failure_count += check_shared_text(4, 0, false, "a line that begins before its text");
  failure_count += check_shared_text(0, 0, true, "a line in the place of its source");
  failure_count += check_shared_text(0, 4, true, "a line that begins inside of its source");
  failure_count += check_shared_text(4, 0, true, "a line that begins before its source");
  return failure_count;
}

/** {@inheritdoc} */
size_t run_line_unit_tests(void) {
  size_t failure_count = test_forms();
  failure_count += test_times();
  failure_count += test_control_characters();
  failure_count += test_two_byte_controls();
  failure_count += test_long_controls();
  failure_count += test_lengths();
  failure_count += test_long_source();
  failure_count += test_cut_letters();
  failure_count += test_refused_lines();
  failure_count += test_missing_places();
  failure_count += test_longest_line();
  failure_count += test_shared_texts();
  return failure_count;
}
