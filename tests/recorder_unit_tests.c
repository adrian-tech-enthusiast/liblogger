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
 * @file recorder_unit_tests.c
 * @brief The tests of the recorder that keeps messages for a test.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "../include/logger.h"
#include "../include/logger_recorder.h"
#include "../include/logger_rule_exceptions.h"
#include "../include/logger_status_codes.h"
#include "recorder_unit_tests.h"

/**
 * What a recorder gives that doesn't run.
 */
#define NOT_RUNNING "(the recorder isn't running)\n"

/**
 * Check what a recorder has, and that it is empty then.
 *
 * @param struct logger_recorder *recorder
 *   The recorder.
 * @param const char *expected
 *   The lines.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_taken(struct logger_recorder *recorder, const char *expected, const char *name) {
  const char *messages = logger_recorder_take(recorder);
  size_t failure_count = unit_test_text(name, messages, expected);
  messages = logger_recorder_take(recorder);
  return failure_count + unit_test_report(name, "nothing is left after the take", messages[0] == '\0');
}

/**
 * Take the messages of a running recorder.
 *
 * @param struct logger_recorder *recorder
 *   The recorder.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_messages(struct logger_recorder *recorder) {
  size_t failure_count = check_taken(recorder, "", "no message at the start");
  logger_log(LOGGER_ERROR, "settings", "the rate is below 0.");
  failure_count += check_taken(recorder, "ERROR settings: the rate is below 0.\n", "one message is one line");
  logger_log(LOGGER_EMERGENCY, "a", "first");
  logger_log(LOGGER_DEBUG, "b", "second\n");
  logger_log_text(LOGGER_INFO, "c", "%s", "third");
  failure_count += check_taken(recorder, "EMERGENCY a: first\nDEBUG b: second \nINFO c: third\n", "three messages of all levels, in their order");
  return failure_count;
}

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
static bool write_morning(char *text_out, size_t size) {
  int length = snprintf(text_out, size, "08:00");
  return length == 5;
}

/**
 * Record a message while the streams have a time. A recorder never has one, so that a test can
 * compare its text.
 *
 * @param struct logger_recorder *recorder
 *   The recorder, which runs.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_no_time(struct logger_recorder *recorder) {
  logger_set_time(write_morning);
  logger_info("tests", "a text");
  logger_set_time(NULL);
  return check_taken(recorder, "INFO tests: a text\n", "a recorder has no time, also when the streams have one");
}

/**
 * Start a recorder a second time, and stop it twice.
 *
 * @param struct logger_recorder *recorder
 *   The recorder, which runs.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_second_calls(struct logger_recorder *recorder) {
  logger_log(LOGGER_INFO, "tests", "a text");
  enum logger_status start_status = logger_recorder_start(recorder);
  size_t failure_count = unit_test_report("logger_recorder_start()", "one that runs is refused", start_status == LOGGER_ADDED_ALREADY);
  failure_count += check_taken(recorder, "INFO tests: a text\n", "its lines stay");
  enum logger_status first_status = logger_recorder_stop(recorder);
  enum logger_status second_status = logger_recorder_stop(recorder);
  failure_count += unit_test_report("logger_recorder_stop()", "it stops once", first_status == LOGGER_OK && second_status == LOGGER_NOT_ADDED);
  return failure_count;
}

/**
 * Take the messages of a recorder that doesn't run. A test that expects silence has
 * to fail then.
 *
 * @param struct logger_recorder *recorder
 *   The recorder, which was stopped.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_stopped(struct logger_recorder *recorder) {
  const char *messages = logger_recorder_take(recorder);
  size_t failure_count = unit_test_text("a recorder that was stopped says so", messages, NOT_RUNNING);
  logger_log(LOGGER_INFO, "tests", "a text for nobody");
  enum logger_status start_status = logger_recorder_start(recorder);
  failure_count += unit_test_report("logger_recorder_start()", "one that was stopped starts again", start_status == LOGGER_OK);
  return failure_count + check_taken(recorder, "", "nothing came in between");
}

/**
 * Fill every place for a destination, and start a recorder then.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_refused_start(void) {
  struct logger_recorder recorders[LOGGER_DESTINATION_LIMIT];
  int refused_count = 0;
  for (int i = 0; i < LOGGER_DESTINATION_LIMIT; i++) {
    enum logger_status status = logger_recorder_start(&recorders[i]);
    refused_count += (status == LOGGER_OK) ? 0 : 1;
  }
  struct logger_recorder late;
  enum logger_status late_status = logger_recorder_start(&late);
  const char *messages = logger_recorder_take(&late);
  size_t failure_count = unit_test_report("logger_recorder_start()", "eight recorders start, and a ninth is refused", refused_count == 0 && late_status == LOGGER_NO_ROOM);
  failure_count += unit_test_text("a recorder that was refused says so", messages, NOT_RUNNING);
  for (int i = 0; i < LOGGER_DESTINATION_LIMIT; i++) {
    enum logger_status status = logger_recorder_stop(&recorders[i]);
    refused_count += (status == LOGGER_OK) ? 0 : 1;
  }
  return failure_count + unit_test_report("logger_recorder_stop()", "each of the eight stops", refused_count == 0);
}

/**
 * Two recorders that a destination wants to stop and to start.
 */
struct recorder_switcher {

  /**
   * The one that runs already.
   *
   * @var struct logger_recorder running.
   */
  struct logger_recorder running;

  /**
   * The one that doesn't run yet.
   *
   * @var struct logger_recorder late.
   */
  struct logger_recorder late;

  /**
   * What logger_recorder_stop() gave.
   *
   * @var enum logger_status stop_status.
   */
  enum logger_status stop_status;

  /**
   * What logger_recorder_start() gave.
   *
   * @var enum logger_status start_status.
   */
  enum logger_status start_status;
};

/**
 * Take a message, and try to stop a recorder and to start another one.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The struct recorder_switcher.
 *
 * @return bool
 *   true.
 */
static bool switch_recorders(const struct logger_message *message, void *context) {
  struct recorder_switcher *switcher = context;
  (void)message;
  switcher->stop_status = logger_recorder_stop(&switcher->running);
  switcher->start_status = logger_recorder_start(&switcher->late);
  return true;
}

/**
 * Stop a recorder and start another one from inside a destination. Both are refused, and the
 * first one goes on.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_calls_from_inside(void) {
  struct recorder_switcher switcher = {.stop_status = LOGGER_OK, .start_status = LOGGER_OK};
  const struct logger_destination destination = {.write_message = switch_recorders, .context = &switcher, .lowest_level = LOGGER_DEBUG};
  enum logger_status start_status = logger_recorder_start(&switcher.running);
  enum logger_status add_status = logger_add_destination(&destination);
  size_t failure_count = unit_test_report("inside of a destination", "a recorder and a destination behind it are there", start_status == LOGGER_OK && add_status == LOGGER_OK);
  logger_log(LOGGER_INFO, "tests", "first");
  failure_count += unit_test_report("inside of a destination", "a recorder can't stop", switcher.stop_status == LOGGER_INSIDE_A_MESSAGE);
  failure_count += unit_test_report("inside of a destination", "a recorder can't start", switcher.start_status == LOGGER_INSIDE_A_MESSAGE);
  enum logger_status remove_status = logger_remove_destination(&destination);
  logger_log(LOGGER_INFO, "tests", "second");
  failure_count += check_taken(&switcher.running, "INFO tests: first\nINFO tests: second\n", "the recorder that couldn't stop goes on");
  const char *messages = logger_recorder_take(&switcher.late);
  failure_count += unit_test_text("the recorder that couldn't start says so", messages, NOT_RUNNING);
  enum logger_status stop_status = logger_recorder_stop(&switcher.running);
  return failure_count + unit_test_report("inside of a destination", "the program can remove both after the message", remove_status == LOGGER_OK && stop_status == LOGGER_OK);
}

/**
 * Record messages that are longer than a line: a finished text, and one with a value.
 *
 * @param struct logger_recorder *recorder
 *   The recorder, which runs and is empty.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_cut_lines(struct logger_recorder *recorder) {
  char text[2 * LOGGER_LINE_SIZE];
  memset(text, 'x', sizeof(text));
  text[sizeof(text) - 1] = '\0';
  logger_log(LOGGER_INFO, "tests", text);

  // "INFO tests: " has 12 letters, the mark 10, and the line feed is one more.
  char expected[LOGGER_LINE_SIZE + 1];
  (void)snprintf(expected, sizeof(expected), "INFO tests: %.1001s [cut off]\n", text);
  size_t failure_count = check_taken(recorder, expected, "a line of a recorder is cut at 1,024 bytes too");
  logger_log_text(LOGGER_INFO, "tests", "%s", text);
  return failure_count + check_taken(recorder, expected, "a long text with a value gives the same line");
}

/**
 * Call each function without a recorder.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_no_recorder(void) {
  enum logger_status start_status = logger_recorder_start(NULL);
  const char *messages = logger_recorder_take(NULL);
  enum logger_status stop_status = logger_recorder_stop(NULL);
  size_t failure_count = unit_test_report("no recorder", "it can't start or stop", start_status == LOGGER_BAD_ARGUMENT && stop_status == LOGGER_BAD_ARGUMENT);
  return failure_count + unit_test_text("no recorder isn't running", messages, NOT_RUNNING);
}

/**
 * Log 8 messages whose lines have 500 bytes, so that 32
 * are left of the 4,032 that a recorder has for lines.
 */
static void log_4000_bytes(void) {
  // "INFO tests: " has 12 letters, and the line feed is one more.
  char text[488];
  memset(text, 'x', sizeof(text));
  text[sizeof(text) - 1] = '\0';
  for (int i = 0; i < 8; i++) {
    logger_log(LOGGER_INFO, "tests", text);
  }
}

/**
 * Fill a recorder nearly, log one message more and a short one, and look at the end.
 *
 * @param struct logger_recorder *recorder
 *   The recorder, which runs and is empty.
 * @param const char *text
 *   The text behind the first 4,000 bytes.
 * @param const char *expected_end
 *   What has to stand behind them.
 * @param size_t expected_lost_count
 *   How many of the two messages find no room.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_full(struct logger_recorder *recorder, const char *text, const char *expected_end, size_t expected_lost_count, const char *name) {
  log_4000_bytes();
  size_t lost_before = logger_lost_count();
  logger_log(LOGGER_INFO, "tests", text);
  logger_log(LOGGER_INFO, "t", "");
  size_t lost_count = logger_lost_count() - lost_before;
  size_t failure_count = unit_test_report("a message without room counts as lost", name, lost_count == expected_lost_count);
  const char *messages = logger_recorder_take(recorder);
  size_t length = strlen(messages);
  if (length < 4000) {
    return failure_count + unit_test_report("a full recorder", "the first 4,000 bytes are there", false);
  }
  return failure_count + unit_test_text(name, &messages[4000], expected_end);
}

/**
 * Log more than a recorder can keep.
 *
 * @param struct logger_recorder *recorder
 *   The recorder, which runs and is empty.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_full(struct logger_recorder *recorder) {
  size_t failure_count = check_full(recorder, "18 letters fill 31", "INFO tests: 18 letters fill 31\n(messages without room: 1)\n", 1, "one byte is left, and the short message finds no room");
  failure_count += check_full(recorder, "19 letters fill 32.", "INFO tests: 19 letters fill 32.\n(messages without room: 1)\n", 1, "a line that fits exactly is there");
  failure_count += check_full(recorder, "20 letters: too many", "(messages without room: 2)\n", 2, "behind a missing line, a short one is missing too");
  logger_log(LOGGER_INFO, "tests", "a text");
  return failure_count + check_taken(recorder, "INFO tests: a text\n", "there is room again after a take");
}

/** {@inheritdoc} */
size_t run_recorder_unit_tests(void) {
  struct logger_recorder recorder;

  // It needs no value before.
  memset(&recorder, 99, sizeof(recorder));
  enum logger_status start_status = logger_recorder_start(&recorder);
  size_t failure_count = unit_test_report("logger_recorder_start()", "a new one starts", start_status == LOGGER_OK);
  failure_count += test_messages(&recorder);
  failure_count += test_no_time(&recorder);
  failure_count += test_second_calls(&recorder);
  failure_count += test_stopped(&recorder);
  failure_count += test_cut_lines(&recorder);
  failure_count += test_full(&recorder);
  enum logger_status stop_status = logger_recorder_stop(&recorder);
  failure_count += unit_test_report("logger_recorder_stop()", "it stops at the end", stop_status == LOGGER_OK);
  failure_count += test_refused_start();
  failure_count += test_calls_from_inside();
  failure_count += test_no_recorder();
  return failure_count;
}
