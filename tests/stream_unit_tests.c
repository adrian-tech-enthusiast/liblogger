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
 * @file stream_unit_tests.c
 * @brief The tests of a stream: one that can't be used, one that changes, and a disk
 *   that is full.
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "../include/logger.h"
#include "../include/logger_status_codes.h"
#include "logger_checks.h"
#include "receiver.h"
#include "stream_unit_tests.h"

/**
 * How many messages go to a full disk.
 */
#define MESSAGE_COUNT 100

/**
 * Check that a stream which can't be used is refused as a destination.
 *
 * @param struct logger_stream *target
 *   The stream, or NULL.
 * @param const char *name
 *   What is wrong with it.
 *
 * @return int
 *   The number of tests that failed. A stream that is taken by mistake is removed again.
 */
static int check_refused_stream(struct logger_stream *target, const char *name) {
  struct logger_destination destination = logger_stream_destination(target, LOGGER_DEBUG);
  enum logger_status status = logger_add_destination(&destination);
  int failure_count = unit_test_report("logger_stream_destination()", status == LOGGER_BAD_ARGUMENT, name);
  if (status == LOGGER_OK) {
    failure_count += check_remove(&destination, LOGGER_OK, name);
  }
  return failure_count;
}

/**
 * Add the streams that can't be used.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_refused_streams(void) {
  struct logger_stream without_file = {NULL, LOGGER_LONG, NULL};
  struct logger_stream below = {stdout, (enum logger_form)-1, NULL};
  struct logger_stream above = {stdout, (enum logger_form)2, NULL};
  int failure_count = check_refused_stream(NULL, "no stream is refused");
  failure_count += check_refused_stream(&without_file, "a stream that wasn't opened is refused");
  failure_count += check_refused_stream(&below, "a form below the first one is refused");
  failure_count += check_refused_stream(&above, "a form above the last one is refused");
  return failure_count;
}

/**
 * Take the file out of a stream while its destination is there.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_stream_that_changes(void) {
  struct logger_stream target = {stdout, LOGGER_LONG, NULL};
  struct logger_destination destination = logger_stream_destination(&target, LOGGER_NOTICE);
  bool is_right = destination.context == &target && destination.lowest_level == LOGGER_NOTICE;
  int failure_count = unit_test_report("logger_stream_destination()", is_right, "it has the stream and the level");
  failure_count += check_add(&destination, LOGGER_OK, "a stream that can be used");
  target.stream = NULL;
  size_t lost_count = count_lost(LOGGER_ERROR);
  failure_count += unit_test_report("logger_stream_destination()", lost_count == 1, "a message counts as lost when the stream is gone");
  return failure_count + check_remove(&destination, LOGGER_OK, "a stream that is gone");
}

/**
 * Change the form of a stream between two messages.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_form_that_changes(void) {
  struct logger_stream target = {.stream = tmpfile(), .form = LOGGER_LONG, .write_time = NULL};
  if (target.stream == NULL) {
    return unit_test_report("a form that changes", 0, "a file for two lines");
  }
  struct logger_destination destination = logger_stream_destination(&target, LOGGER_NOTICE);
  int failure_count = check_add(&destination, LOGGER_OK, "a stream whose form changes");
  logger_log(LOGGER_NOTICE, "tests", "first");
  target.form = LOGGER_SHORT;
  logger_log(LOGGER_NOTICE, "tests", "second");
  static const char expected[] = "NOTICE tests: first\nNotice: second\n";
  bool is_same = (unit_test_stream_holds(target.stream, expected, sizeof(expected) - 1) != 0);
  failure_count += unit_test_report("a form that changes", is_same, "each message takes the form that the stream has then");
  failure_count += check_remove(&destination, LOGGER_OK, "the stream whose form changed");
  int close_status = fclose(target.stream);
  return failure_count + unit_test_report("a form that changes", close_status == 0, "the file is closed");
}

/**
 * Log many messages, and look at errno after each one.
 *
 * @return int
 *   How many of them changed it.
 */
static int log_and_count_changes(void) {
  int change_count = 0;
  for (int i = 0; i < MESSAGE_COUNT; i++) {
    errno = EACCES;
    logger_log(LOGGER_INFO, "tests", "a text");
    if (errno != EACCES) {
      change_count++;
    }
  }
  return change_count;
}

/**
 * Log to a stream whose disk is full, and to a receiver.
 *
 * @param struct logger_stream *target
 *   The stream.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   The number of tests that failed.
 */
static int check_full_disk(struct logger_stream *target, const char *name) {
  struct receiver receiver = {.answer = true};
  struct logger_destination full = logger_stream_destination(target, LOGGER_INFO);
  struct logger_destination second = receiver_destination(&receiver, LOGGER_INFO);
  int failure_count = check_add(&full, LOGGER_OK, name);
  enum logger_status add_status = logger_add_destination(&second);
  failure_count += unit_test_report(name, add_status == LOGGER_OK, "a second destination stands behind it");
  size_t lost_before = logger_lost_count();
  int change_count = log_and_count_changes();
  size_t lost_count = logger_lost_count() - lost_before;
  failure_count += unit_test_report(name, lost_count == MESSAGE_COUNT, "each of 100 messages counts as lost");
  failure_count += unit_test_report(name, receiver.message_count == MESSAGE_COUNT, "the second destination gets all of them");
  failure_count += unit_test_report(name, change_count == 0, "errno is as it was before");
  enum logger_status remove_status = logger_remove_destination(&second);
  failure_count += unit_test_report(name, remove_status == LOGGER_OK, "the second destination is removed");
  return failure_count + check_remove(&full, LOGGER_OK, name);
}

/**
 * Open a full disk, and log to it.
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
  struct logger_stream target = {unit_test_open_full_disk(), LOGGER_LONG, NULL};
  if (target.stream == NULL) {
    return unit_test_report(name, 0, "/dev/full is there");
  }
  int buffer_status = setvbuf(target.stream, NULL, mode, BUFSIZ);
  int failure_count = unit_test_report(name, buffer_status == 0, "the stream is buffered as asked");
  failure_count += check_full_disk(&target, name);

  // Its last lines may still wait for the full disk.
  (void)fclose(target.stream);
  return failure_count;
}

/**
 * Let a stream fail, and then work again. Its mark for an error stays set, and must
 * not make the later messages count as lost.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_old_error(void) {
  struct logger_stream target = {fopen("/dev/null", "w"), LOGGER_LONG, NULL};
  if (target.stream == NULL) {
    return unit_test_report("an old error", 0, "/dev/null is there");
  }

  // Reading from a stream that can only write fails, and sets the mark.
  int letter = fgetc(target.stream);
  bool has_error = (ferror(target.stream) != 0);
  int failure_count = unit_test_report("an old error", letter == EOF && has_error, "the stream has failed once");
  struct logger_destination destination = logger_stream_destination(&target, LOGGER_INFO);
  failure_count += check_add(&destination, LOGGER_OK, "a stream with an old error");
  size_t lost_count = count_lost(LOGGER_INFO);
  failure_count += unit_test_report("an old error", lost_count == 0, "a message after it isn't lost");
  failure_count += check_remove(&destination, LOGGER_OK, "the stream with an old error");
  int close_status = fclose(target.stream);
  return failure_count + unit_test_report("an old error", close_status == 0, "the stream is closed");
}

/** {@inheritdoc} */
int run_stream_unit_tests(void) {
  int failure_count = test_refused_streams();
  failure_count += test_stream_that_changes();
  failure_count += test_form_that_changes();
  failure_count += test_full_disk(_IOFBF, "a full disk, and a stream with a buffer");
  failure_count += test_full_disk(_IONBF, "a full disk, and a stream without one");
  failure_count += test_old_error();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
