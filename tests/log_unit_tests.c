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
 * @file log_unit_tests.c
 * @brief The tests of a message on its way: its level, its text, and wrong calls.
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <test.h>
#include "../include/logger.h"
#include "../include/logger_rule_exceptions.h"
#include "../include/logger_status_codes.h"
#include "log_unit_tests.h"
#include "logger_checks.h"
#include "receiver.h"

/**
 * How many levels there are.
 */
#define LEVEL_COUNT 8

/**
 * The levels, each at the place of the number that syslog has for it (RFC 5424, table
 * 2).
 */
static const enum logger_level levels[LEVEL_COUNT] = {LOGGER_EMERGENCY, LOGGER_ALERT, LOGGER_CRITICAL, LOGGER_ERROR, LOGGER_WARNING, LOGGER_NOTICE, LOGGER_INFO, LOGGER_DEBUG};

/**
 * Compare each level with its number.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_numbers(void) {
  int wrong_count = 0;
  for (int number = 0; number < LEVEL_COUNT; number++) {
    if ((int)levels[number] != number) {
      wrong_count++;
    }
  }
  return unit_test_report("enum logger_level", "the eight levels have the numbers of syslog", wrong_count == 0);
}

/**
 * Tell whether a message of a level comes when it has to, and logger_is_on() says
 * the same.
 *
 * @param struct receiver *receiver
 *   The only receiver.
 * @param enum logger_level level
 *   The level.
 * @param bool is_expected
 *   true when the receiver takes this level; otherwise false.
 *
 * @return bool
 *   true when all is right; otherwise false.
 */
static bool level_is_right(struct receiver *receiver, enum logger_level level, bool is_expected) {
  receiver->message_count = 0;
  logger_log(level, "tests", "a text");
  bool is_on = logger_is_on(level);
  int expected_count = is_expected ? 1 : 0;
  if (receiver->message_count != expected_count || is_on != is_expected) {
    return false;
  }
  return !is_expected || receiver->last.level == level;
}

/**
 * Send each level to a receiver.
 *
 * @param int lowest
 *   The number of the least important level that it takes.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_lowest_level(int lowest) {
  struct receiver receiver = {.answer = true};
  struct logger_destination destination = receiver_destination(&receiver, levels[lowest]);

  // 31 bytes, because the number has one digit.
  char name[80];
  (void)snprintf(name, sizeof(name), "a destination down to level %d", lowest);
  size_t failure_count = check_add(&destination, LOGGER_OK, name);
  int wrong_count = 0;
  for (int number = 0; number < LEVEL_COUNT; number++) {
    if (!level_is_right(&receiver, levels[number], number <= lowest)) {
      wrong_count++;
    }
  }
  failure_count += unit_test_report(name, "it gets that level and all above", wrong_count == 0);
  return failure_count + check_remove(&destination, LOGGER_OK, name);
}

/**
 * Send each level to a receiver for each lowest level.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_levels(void) {
  size_t failure_count = 0;
  for (int lowest = 0; lowest < LEVEL_COUNT; lowest++) {
    failure_count += check_lowest_level(lowest);
  }
  return failure_count;
}

/**
 * A call that sends nothing, and counts as a lost message.
 */
struct wrong_call {

  /**
   * What is wrong.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The level.
   *
   * @var enum logger_level level.
   */
  enum logger_level level;

  /**
   * The source.
   *
   * @var const char *source.
   */
  const char *source;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;
};

/**
 * The wrong calls. Each differs in one thing from a right one.
 */
static const struct wrong_call wrong_calls[] = {
  {"a level below the first one", (enum logger_level)-1, "tests", "a text"},
  {"a level above the last one", (enum logger_level)8, "tests", "a text"},
  {"no source", LOGGER_EMERGENCY, NULL, "a text"},
  {"no text", LOGGER_EMERGENCY, "tests", NULL},
};

/**
 * Make a wrong call of both functions that take a level. Without a text, the second one has no
 * format.
 *
 * @param const struct wrong_call *test
 *   The call.
 * @param const struct receiver *receiver
 *   Who must not get a message.
 * @param const char *subject
 *   Who listens.
 *
 * @return size_t
 *   0 when nothing comes, and each call counts once; otherwise 1.
 */
static size_t check_wrong_call(const struct wrong_call *test, const struct receiver *receiver, const char *subject) {
  int message_count = receiver->message_count;
  size_t lost_before = logger_lost_count();
  logger_log(test->level, test->source, test->text);
  logger_log_text(test->level, test->source, (test->text == NULL) ? NULL : "%s", "a text");
  size_t lost_count = logger_lost_count() - lost_before;
  return unit_test_report(subject, test->name, lost_count == 2 && receiver->message_count == message_count);
}

/**
 * Make each wrong call.
 *
 * @param const struct receiver *receiver
 *   Who must not get a message.
 * @param const char *subject
 *   Who listens.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_wrong_calls(const struct receiver *receiver, const char *subject) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(wrong_calls) / sizeof(wrong_calls[0]); i++) {
    failure_count += check_wrong_call(&wrong_calls[i], receiver, subject);
  }
  bool is_below_on = logger_is_on((enum logger_level)-1);
  bool is_above_on = logger_is_on((enum logger_level)8);
  return failure_count + unit_test_report(subject, "logger_is_on() gives false for a level that isn't one", !is_below_on && !is_above_on);
}

/**
 * Compare the last message of a receiver, field by field.
 *
 * @param const struct receiver *receiver
 *   The receiver.
 * @param const char *expected_text
 *   The text. The source has to be "tests".
 * @param bool is_cut_off
 *   true when the message has to say that its text was cut off; otherwise false.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_last_message(const struct receiver *receiver, const char *expected_text, bool is_cut_off, const char *name) {
  int source_difference = strcmp(receiver->last.source, "tests");
  size_t failure_count = unit_test_report(name, "it has its source", source_difference == 0);
  failure_count += unit_test_text(name, receiver->text, expected_text);
  return failure_count + unit_test_report(name, "it says whether its text was cut off", receiver->last.is_cut_off == is_cut_off);
}

/**
 * A function that sends a message of one level.
 */
struct short_form {

  /**
   * Its name.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function.
   *
   * @var void (*log)(const char *source, const char *text).
   */
  void (*log)(const char *source, const char *text);

  /**
   * The level.
   *
   * @var enum logger_level level.
   */
  enum logger_level level;
};

/**
 * Log with each function that has its level in the name. The text looks like a format, and has to
 * arrive as it is.
 *
 * @param const struct receiver *receiver
 *   Who gets the messages.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_short_forms(const struct receiver *receiver) {
  static const struct short_form forms[] = {
    {"logger_error()", logger_error, LOGGER_ERROR},
    {"logger_warning()", logger_warning, LOGGER_WARNING},
    {"logger_info()", logger_info, LOGGER_INFO},
    {"logger_debug()", logger_debug, LOGGER_DEBUG},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(forms) / sizeof(forms[0]); i++) {
    size_t lost_before = logger_lost_count();
    forms[i].log("tests", "100%s of 20%d%n");
    failure_count += check_last_message(receiver, "100%s of 20%d%n", false, forms[i].name);
    failure_count += unit_test_report(forms[i].name, "it has its level", receiver->last.level == forms[i].level);
    forms[i].log(NULL, "a text");
    forms[i].log("tests", NULL);
    size_t lost_count = logger_lost_count() - lost_before;
    failure_count += unit_test_report(forms[i].name, "a call without a source or a text is lost", lost_count == 2);
  }
  return failure_count;
}

/**
 * Log a text with as many letters as asked for, and look at what comes.
 *
 * @param const struct receiver *receiver
 *   Who gets the message.
 * @param int letter_count
 *   How many letters the text has.
 * @param int expected_count
 *   How many of them have to come.
 * @param const char *name
 *   What is special about the number.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_length(const struct receiver *receiver, int letter_count, int expected_count, const char *name) {
  char letters[2 * LOGGER_LINE_SIZE];
  memset(letters, 'x', sizeof(letters));
  letters[expected_count] = '\0';
  logger_log_text(LOGGER_NOTICE, "tests", "%0*d", letter_count, 0);
  for (int i = 0; i < expected_count; i++) {
    letters[i] = '0';
  }
  return check_last_message(receiver, letters, expected_count < letter_count, name);
}

/**
 * Log finished texts, and texts with values in them.
 *
 * @param const struct receiver *receiver
 *   Who gets the messages.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_texts(const struct receiver *receiver) {
  logger_log(LOGGER_NOTICE, "tests", "a finished text");
  size_t failure_count = check_last_message(receiver, "a finished text", false, "a finished text");
  logger_log_text(LOGGER_NOTICE, "tests", "only %d of %zu runs of '%s' finished: %.1f%%.", 180, (size_t)200, "a", 90.0);
  failure_count += check_last_message(receiver, "only 180 of 200 runs of 'a' finished: 90.0%.", false, "a text with four values");
  logger_log_text(LOGGER_NOTICE, "tests", "no value");
  failure_count += check_last_message(receiver, "no value", false, "a text without a value");
  logger_log_text(LOGGER_NOTICE, "tests", "%s", "");
  failure_count += check_last_message(receiver, "", false, "a value that is an empty text");
  failure_count += check_length(receiver, LOGGER_LINE_SIZE - 1, LOGGER_LINE_SIZE - 1, "a text that fits exactly");
  failure_count += check_length(receiver, LOGGER_LINE_SIZE, LOGGER_LINE_SIZE - 1, "a text that is one letter too long");
  return failure_count + check_length(receiver, 5000, LOGGER_LINE_SIZE - 1, "a text that is far too long");
}

/**
 * A message about a file, and the text that has to come.
 */
struct file_case {

  /**
   * What is special about it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What happened.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The path.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * Why, or NULL.
   *
   * @var const char *reason.
   */
  const char *reason;

  /**
   * The text of the message.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Log messages about a file.
 *
 * @param const struct receiver *receiver
 *   Who gets the messages.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_files(const struct receiver *receiver) {
  static const struct file_case cases[] = {
    {"a file and a reason", "cannot open", "/etc/a.csv", "No such file", "cannot open '/etc/a.csv': No such file."},
    {"a reason with a full stop", "cannot open", "a.csv", "It is not there.", "cannot open 'a.csv': It is not there."},
    {"a reason that is a full stop", "cannot open", "a.csv", ".", "cannot open 'a.csv': ."},
    {"no reason", "this file is there already:", "a.csv", NULL, "this file is there already: 'a.csv'."},
    {"an empty reason", "read", "a.csv", "", "read 'a.csv'."},
    {"an empty path", "cannot open", "", "No such file", "cannot open '': No such file."},
    {"a file with three formats", "100%s", "%d%n.csv", "%s", "100%s '%d%n.csv': %s."},
  };
  size_t failure_count = 0;
  int wrong_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    logger_log_file(LOGGER_CRITICAL, "tests", cases[i].text, cases[i].path, cases[i].reason);
    failure_count += check_last_message(receiver, cases[i].expected, false, cases[i].name);
    wrong_count += (receiver->last.level == LOGGER_CRITICAL) ? 0 : 1;
  }
  return failure_count + unit_test_report("logger_log_file()", "each message has the level of the call", wrong_count == 0);
}

/**
 * Log a path that begins with a letter of two bytes, and look at what is shown of it.
 *
 * @param const struct receiver *receiver
 *   Who gets the message.
 * @param size_t later_count
 *   How many letters of one byte follow.
 * @param bool is_whole
 *   Whether the first letter has to be there.
 * @param const char *name
 *   What is special about the length.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_path(const struct receiver *receiver, size_t later_count, bool is_whole, const char *name) {
  char letters[2 * LOGGER_PATH_LENGTH] = "";
  memset(letters, 'p', later_count);
  char path[sizeof(letters) + 2];
  (void)snprintf(path, sizeof(path), "\xc3\xa9%s", letters);
  char expected[3 * LOGGER_PATH_LENGTH];
  (void)snprintf(expected, sizeof(expected), "read '%s'.", is_whole ? path : letters);
  logger_log_file(LOGGER_INFO, "tests", "read", path, NULL);
  return check_last_message(receiver, expected, false, name);
}

/**
 * Log paths around the limit, and a text that leaves no room for the path.
 *
 * @param const struct receiver *receiver
 *   Who gets the messages.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_long_files(const struct receiver *receiver) {
  size_t failure_count = check_path(receiver, LOGGER_PATH_LENGTH - 2, true, "a path that is as long as the limit");
  failure_count += check_path(receiver, LOGGER_PATH_LENGTH - 1, false, "a path whose first letter has half its room");
  failure_count += check_path(receiver, LOGGER_PATH_LENGTH, false, "a path with one letter more than the limit");
  char text[LOGGER_LINE_SIZE] = "";
  memset(text, 't', LOGGER_LINE_SIZE - 4);
  char expected[LOGGER_LINE_SIZE + 8];
  (void)snprintf(expected, sizeof(expected), "%s 'a", text);
  logger_log_file(LOGGER_INFO, "tests", text, "a.csv", "No such file");
  return failure_count + check_last_message(receiver, expected, true, "a text that leaves no room for the path");
}

/**
 * Log messages about a file that miss something. Each counts as lost.
 *
 * @param const struct receiver *receiver
 *   Who gets no message.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_wrong_files(const struct receiver *receiver) {
  size_t lost_before = logger_lost_count();
  int message_count = receiver->message_count;
  logger_log_file(LOGGER_ERROR, "tests", "cannot open", NULL, "No such file");
  logger_log_file(LOGGER_ERROR, "tests", NULL, "a.csv", "No such file");
  logger_log_file(LOGGER_ERROR, NULL, "cannot open", "a.csv", "No such file");
  logger_log_file((enum logger_level)8, "tests", "cannot open", "a.csv", "No such file");
  size_t lost_count = logger_lost_count() - lost_before;
  size_t failure_count = unit_test_report("logger_log_file()", "a call without a path, a text, a source or a level is lost", lost_count == 4);
  return failure_count + unit_test_report("logger_log_file()", "a wrong call sends nothing", receiver->message_count == message_count);
}

/**
 * Log a wide character that the language "C" can't write. printf() fails then, and sets errno.
 *
 * @param const struct receiver *receiver
 *   Who gets the message.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_failed_text(const struct receiver *receiver) {
  errno = EACCES;
  logger_log_text(LOGGER_NOTICE, "tests", "the letter %lc", (wint_t)0x20AC);
  int error_number = errno;
  errno = 0;
  size_t failure_count = check_last_message(receiver, "(this message could not be written)", false, "a value that can't be written");
  return failure_count + unit_test_report("logger_log_text()", "errno is as it was before, also after a value that can't be written", error_number == EACCES);
}

/**
 * Log with each function while errno holds an error. The receiver changes it.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_error_number(void) {
  errno = EACCES;
  logger_log(LOGGER_NOTICE, "tests", "a text");
  int after_log = errno;
  errno = EACCES;
  logger_log_text(LOGGER_NOTICE, "tests", "text %d", 2);
  int after_text = errno;
  errno = EACCES;
  logger_log_file(LOGGER_NOTICE, "tests", "cannot open", "a.csv", "No such file");
  int after_file = errno;
  errno = 0;
  size_t failure_count = unit_test_report("logger_log()", "errno is as it was before", after_log == EACCES);
  failure_count += unit_test_report("logger_log_file()", "errno is as it was before", after_file == EACCES);
  return failure_count + unit_test_report("logger_log_text()", "errno is as it was before", after_text == EACCES);
}

/**
 * Tell whether logger_log_text() formats a text. Its format has a "%n", which writes down how many
 * letters stand in front of it.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool is_formatted(void) {
  int letter_count = -1;
  logger_log_text(LOGGER_INFO, "tests", "four%n", &letter_count);
  return letter_count == 4;
}

/**
 * Check that a text is formatted only when somebody takes its level.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_cost(void) {
  struct receiver receiver = {.answer = true};
  bool is_alone_formatted = is_formatted();
  struct logger_destination destination = receiver_destination(&receiver, LOGGER_NOTICE);
  size_t failure_count = check_add(&destination, LOGGER_OK, "a receiver that doesn't take the level");
  bool is_unwanted_formatted = is_formatted();
  failure_count += check_remove(&destination, LOGGER_OK, "the receiver that doesn't take the level");
  destination.lowest_level = LOGGER_INFO;
  failure_count += check_add(&destination, LOGGER_OK, "a receiver that takes the level");
  bool is_wanted_formatted = is_formatted();
  failure_count += check_remove(&destination, LOGGER_OK, "the receiver that takes the level");
  failure_count += unit_test_report("a text with values", "it isn't formatted when nobody takes its level", !is_alone_formatted && !is_unwanted_formatted);
  return failure_count + unit_test_report("a text with values", "it is formatted when somebody does", is_wanted_formatted);
}

/**
 * Look at the messages that a receiver for every level gets.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_messages(void) {
  struct receiver receiver = {.answer = true};
  size_t failure_count = test_wrong_calls(&receiver, "a wrong call while nobody listens");
  struct logger_destination destination = receiver_destination(&receiver, LOGGER_DEBUG);
  failure_count += check_add(&destination, LOGGER_OK, "a receiver for every level");
  failure_count += test_wrong_calls(&receiver, "a wrong call while somebody listens");
  failure_count += test_short_forms(&receiver);
  failure_count += test_texts(&receiver);
  failure_count += test_files(&receiver);
  failure_count += test_long_files(&receiver);
  failure_count += test_wrong_files(&receiver);
  failure_count += test_failed_text(&receiver);
  failure_count += test_error_number();
  return failure_count + check_remove(&destination, LOGGER_OK, "the receiver for every level");
}

/** {@inheritdoc} */
size_t run_log_unit_tests(void) {
  size_t failure_count = test_numbers();
  failure_count += test_levels();
  failure_count += test_messages();
  failure_count += test_cost();
  return failure_count;
}
