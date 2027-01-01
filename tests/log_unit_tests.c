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
 * @brief The tests of a message on its way: its level, its length, and wrong calls.
 */

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/logger.h"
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
 * @return int
 *   The number of tests that failed.
 */
static int test_numbers(void) {
  int wrong_count = 0;
  for (int number = 0; number < LEVEL_COUNT; number++) {
    if ((int)levels[number] != number) {
      wrong_count++;
    }
  }
  return unit_test_report("enum logger_level", wrong_count == 0, "the eight levels have the numbers of syslog");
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
 * @return int
 *   The number of tests that failed.
 */
static int check_lowest_level(int lowest) {
  struct receiver receiver = {.answer = true};
  struct logger_destination destination = receiver_destination(&receiver, levels[lowest]);

  // 31 bytes, because the number has one digit.
  char name[80];
  (void)snprintf(name, sizeof(name), "a destination down to level %d", lowest);
  int failure_count = check_add(&destination, LOGGER_OK, name);
  int wrong_count = 0;
  for (int number = 0; number < LEVEL_COUNT; number++) {
    if (!level_is_right(&receiver, levels[number], number <= lowest)) {
      wrong_count++;
    }
  }
  failure_count += unit_test_report(name, wrong_count == 0, "it gets that level and all above");
  return failure_count + check_remove(&destination, LOGGER_OK, name);
}

/**
 * Send each level to a receiver for each lowest level.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_levels(void) {
  int failure_count = 0;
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
 * Make a wrong call of both functions, and of the second one also with the length of
 * a failed snprintf().
 *
 * @param const struct wrong_call *test
 *   The call.
 * @param const struct receiver *receiver
 *   Who must not get a message.
 * @param const char *subject
 *   Who listens.
 *
 * @return int
 *   0 when nothing comes, and each call counts once; otherwise 1.
 */
static int check_wrong_call(const struct wrong_call *test, const struct receiver *receiver, const char *subject) {
  int message_count = receiver->message_count;
  size_t lost_before = logger_lost_count();
  logger_log(test->level, test->source, test->text);
  logger_log_formatted(test->level, test->source, test->text, 6);
  logger_log_formatted(test->level, test->source, test->text, -1);
  size_t lost_count = logger_lost_count() - lost_before;
  return unit_test_report(subject, lost_count == 3 && receiver->message_count == message_count, test->name);
}

/**
 * Make each wrong call.
 *
 * @param const struct receiver *receiver
 *   Who must not get a message.
 * @param const char *subject
 *   Who listens.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_wrong_calls(const struct receiver *receiver, const char *subject) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(wrong_calls) / sizeof(wrong_calls[0]); i++) {
    failure_count += check_wrong_call(&wrong_calls[i], receiver, subject);
  }
  bool is_below_on = logger_is_on((enum logger_level)-1);
  bool is_above_on = logger_is_on((enum logger_level)8);
  return failure_count + unit_test_report(subject, !is_below_on && !is_above_on, "logger_is_on() gives false for a level that isn't one");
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
 * @return int
 *   The number of tests that failed.
 */
static int check_last_message(const struct receiver *receiver, const char *expected_text, bool is_cut_off, const char *name) {
  int source_difference = strcmp(receiver->last.source, "tests");
  int failure_count = unit_test_report(name, source_difference == 0, "it has its source");
  failure_count += unit_test_text(name, receiver->text, expected_text);
  return failure_count + unit_test_report(name, receiver->last.is_cut_off == is_cut_off, "it says whether its text was cut off");
}

/**
 * A length, and whether the message has to say that its text was cut off.
 */
struct length_case {

  /**
   * What is special about it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What snprintf() is said to have given for it.
   *
   * @var int length.
   */
  int length;

  /**
   * The text of the message that comes.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * true when the text was cut off; otherwise false.
   *
   * @var bool is_cut_off.
   */
  bool is_cut_off;
};

/**
 * What stands in the place of a text that is longer than its length.
 */
#define LONGER_TEXT "(this message is longer than its given length)"

/**
 * The lengths.
 */
static const struct length_case length_cases[] = {
  {"a text that fits exactly", "a text", 6, "a text", false},
  {"a text that is one letter too long", "a text", 7, "a text", true},
  {"a text that is far too long", "a text", INT_MAX, "a text", true},
  {"a length that is one too small", "a text", 5, LONGER_TEXT, false},
  {"a length of 0 for a text", "a text", 0, LONGER_TEXT, false},
  {"a number in the place of a length", "only %d runs finished.", 3, LONGER_TEXT, false},
  {"an empty text", "", 0, "", false},
  {"a text of which nothing is left", "", 6, "", true},
};

/**
 * Log a finished text, and a text for each length.
 *
 * @param const struct receiver *receiver
 *   Who gets the messages.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_texts(const struct receiver *receiver) {
  logger_log(LOGGER_NOTICE, "tests", "a finished text");
  int failure_count = check_last_message(receiver, "a finished text", false, "a finished text");
  for (size_t i = 0; i < sizeof(length_cases) / sizeof(length_cases[0]); i++) {
    const struct length_case *test = &length_cases[i];
    logger_log_formatted(LOGGER_NOTICE, "tests", test->text, test->length);
    failure_count += check_last_message(receiver, test->expected, test->is_cut_off, test->name);
  }
  return failure_count;
}

/**
 * Log a text whose snprintf() failed. It has no end, and ASan and Valgrind see
 * whoever looks for it.
 *
 * @param const struct receiver *receiver
 *   Who gets the message.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_failed_text(const struct receiver *receiver) {
  char *text = malloc(3);
  if (text == NULL) {
    return unit_test_report("a negative length", 0, "a block for a text");
  }
  memset(text, 'x', 3);
  logger_log_formatted(LOGGER_NOTICE, "tests", text, -1);
  free(text);
  return check_last_message(receiver, "(this message could not be written)", false, "a negative length");
}

/**
 * Log with each function while errno holds an error. The receiver changes it.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_error_number(void) {
  errno = EACCES;
  logger_log(LOGGER_NOTICE, "tests", "a text");
  int after_text = errno;
  errno = EACCES;
  logger_log_formatted(LOGGER_NOTICE, "tests", "a text", 6);
  int after_formatted = errno;
  errno = EACCES;
  logger_log_formatted(LOGGER_NOTICE, "tests", "a text", -1);
  int after_failed = errno;
  errno = 0;
  int failure_count = unit_test_report("logger_log()", after_text == EACCES, "errno is as it was before");
  failure_count += unit_test_report("logger_log_formatted()", after_formatted == EACCES, "errno is as it was before");
  return failure_count + unit_test_report("logger_log_formatted()", after_failed == EACCES, "errno is as it was before, also after a negative length");
}

/**
 * Look at the messages that a receiver for every level gets.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_messages(void) {
  struct receiver receiver = {.answer = true};
  int failure_count = test_wrong_calls(&receiver, "a wrong call while nobody listens");
  struct logger_destination destination = receiver_destination(&receiver, LOGGER_DEBUG);
  failure_count += check_add(&destination, LOGGER_OK, "a receiver for every level");
  failure_count += test_wrong_calls(&receiver, "a wrong call while somebody listens");
  failure_count += test_texts(&receiver);
  failure_count += test_failed_text(&receiver);
  failure_count += test_error_number();
  return failure_count + check_remove(&destination, LOGGER_OK, "the receiver for every level");
}

/** {@inheritdoc} */
int run_log_unit_tests(void) {
  int failure_count = test_numbers();
  failure_count += test_levels();
  failure_count += test_messages();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
