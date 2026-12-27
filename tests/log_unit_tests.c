/**
 * @file log_unit_tests.c
 * @brief The tests of a message on its way: its level, its length, and wrong calls.
 */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/logger.h"
#include "log_unit_tests.h"
#include "recorder.h"

/**
 * The number that syslog has for each level (RFC 5424, table 2).
 */
static const enum logger_level levels[] = {LOGGER_EMERGENCY, LOGGER_ALERT, LOGGER_CRITICAL, LOGGER_ERROR, LOGGER_WARNING, LOGGER_NOTICE, LOGGER_INFO, LOGGER_DEBUG};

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
   * @var int level.
   */
  int level;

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
  {"a level below the first one", -1, "tests", "a text"},
  {"a level above the last one", 8, "tests", "a text"},
  {"no source", 0, NULL, "a text"},
  {"no text", 0, "tests", NULL},
};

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
   * 1 when the text was cut off; otherwise 0.
   *
   * @var int is_cut_off.
   */
  int is_cut_off;
};

/**
 * The lengths.
 */
static const struct length_case length_cases[] = {
  {"a text that fits exactly", "a text", 6, 0},
  {"a text that is one letter too long", "a text", 7, 1},
  {"a text that is far too long", "a text", INT_MAX, 1},
  {"a length that is too small", "a text", 5, 0},
  {"an empty text", "", 0, 0},
  {"a text of which nothing is left", "", 6, 1},
};

/**
 * Send each level to a destination for each lowest level.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_levels(void) {
  int failure_count = 0;
  for (int lowest = 0; lowest < 8; lowest++) {
    struct recorder recorder = {.answer = 0};
    struct logger_destination destination = {record_message, &recorder, levels[lowest]};
    int add_status = logger_add_destination(&destination);
    int wrong_count = add_status;
    for (int level = 0; level < 8; level++) {
      int count_before = recorder.message_count;
      logger_log(levels[level], "tests", "a text");
      int has_come = recorder.message_count - count_before;
      int is_expected = level <= lowest;
      int is_on = logger_is_on(levels[level]);
      if (has_come != is_expected || is_on != is_expected || (int)levels[level] != level) {
        wrong_count++;
      }
      if (is_expected == 1 && recorder.last.level != levels[level]) {
        wrong_count++;
      }
    }
    logger_remove_destination(&destination);

    // 60 bytes, because the number has one digit.
    char name[80];
    (void)snprintf(name, sizeof(name), "a destination down to level %d gets that level and all above", lowest);
    failure_count += unit_test_report("logger_log()", wrong_count == 0, name);
  }
  return failure_count;
}

/**
 * Make each wrong call.
 *
 * @param const struct recorder *recorder
 *   A recorder that gets each message, or NULL when there is no destination.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_wrong_calls(const struct recorder *recorder) {
  int failure_count = 0;
  size_t case_count = sizeof(wrong_calls) / sizeof(wrong_calls[0]);
  for (size_t i = 0; i < case_count; i++) {
    const struct wrong_call *test = &wrong_calls[i];
    size_t lost_before = logger_lost_count();
    logger_log((enum logger_level)test->level, test->source, test->text);
    logger_log_formatted((enum logger_level)test->level, test->source, test->text, 6);
    logger_log_formatted((enum logger_level)test->level, test->source, test->text, -1);
    size_t lost_count = logger_lost_count() - lost_before;
    int message_count = 0;
    if (recorder != NULL) {
      message_count = recorder->message_count;
    }
    failure_count += unit_test_report("a wrong call is lost", lost_count == 3 && message_count == 0, test->name);
  }
  int is_below_on = logger_is_on((enum logger_level)-1);
  int is_above_on = logger_is_on((enum logger_level)8);
  failure_count += unit_test_report("logger_is_on()", is_below_on == 0 && is_above_on == 0, "nobody listens to a level that isn't one");
  return failure_count;
}

/**
 * Look at a message, field by field, for each length.
 *
 * @param const struct recorder *recorder
 *   A recorder that gets each message.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_lengths(const struct recorder *recorder) {
  int failure_count = 0;
  size_t case_count = sizeof(length_cases) / sizeof(length_cases[0]);
  for (size_t i = 0; i < case_count; i++) {
    const struct length_case *test = &length_cases[i];
    logger_log_formatted(LOGGER_NOTICE, "tests", test->text, test->length);
    int source_difference = strcmp(recorder->last.source, "tests");
    int text_difference = strcmp(recorder->text, test->text);
    int is_cut_off_right = recorder->last.is_cut_off == test->is_cut_off;
    failure_count += unit_test_report("the length", source_difference == 0 && text_difference == 0 && is_cut_off_right, test->name);
  }
  return failure_count;
}

/**
 * Log a text that is finished, and look at the message.
 *
 * @param const struct recorder *recorder
 *   What gets the messages.
 *
 * @return int
 *   0 when it is right; otherwise 1.
 */
static int test_finished_text(const struct recorder *recorder) {
  logger_log(LOGGER_NOTICE, "tests", "a finished text");
  int source_difference = strcmp(recorder->last.source, "tests");
  int text_difference = strcmp(recorder->text, "a finished text");
  int is_right = source_difference == 0 && text_difference == 0 && recorder->last.is_cut_off == 0;
  return unit_test_report("logger_log()", is_right, "a finished text comes as it is");
}

/**
 * Log a text whose snprintf() failed. It has no end, and ASan and Valgrind see
 * whoever looks for it.
 *
 * @param const struct recorder *recorder
 *   A recorder that gets each message.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_failed_text(const struct recorder *recorder) {
  char *text = malloc(3);
  if (text == NULL) {
    return unit_test_report("a negative length", 0, "a block for a text");
  }
  memset(text, 'x', 3);
  logger_log_formatted(LOGGER_NOTICE, "tests", text, -1);
  int difference = strcmp(recorder->text, "(this message could not be written)");
  int is_cut_off = recorder->last.is_cut_off;
  free(text);
  return unit_test_report("a negative length", difference == 0 && is_cut_off == 0, "the message says so, and nobody reads the text");
}

/**
 * Log while errno holds an error. The recorder changes it.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_error_number(void) {
  errno = EACCES;
  logger_log(LOGGER_NOTICE, "tests", "a text");
  int error_number = errno;
  errno = 0;
  return unit_test_report("logger_log()", error_number == EACCES, "errno is as it was before");
}

/** {@inheritdoc} */
int run_log_unit_tests(void) {
  int failure_count = test_levels();
  failure_count += test_wrong_calls(NULL);
  struct recorder recorder = {.answer = 0};
  struct logger_destination destination = {record_message, &recorder, LOGGER_DEBUG};
  int add_status = logger_add_destination(&destination);
  if (add_status != 0) {
    return EXIT_FAILURE;
  }
  failure_count += test_wrong_calls(&recorder);
  failure_count += test_lengths(&recorder);
  failure_count += test_finished_text(&recorder);
  failure_count += test_failed_text(&recorder);
  failure_count += test_error_number();
  logger_remove_destination(&destination);
  if (failure_count > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
