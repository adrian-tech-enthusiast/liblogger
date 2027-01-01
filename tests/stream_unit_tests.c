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
 * @brief The tests of the streams: how they are added and removed, what they get, and a disk that
 *   is full.
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
 * One stream more than the logger takes.
 */
#define STREAM_COUNT (LOGGER_DESTINATION_LIMIT + 1)

/**
 * Add the streams that are refused: each call differs in one thing from a right one. Then remove
 * what isn't there.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_refused_streams(void) {
  int failure_count = check_add_stream(NULL, LOGGER_DEBUG, LOGGER_BAD_ARGUMENT, "no stream is refused");
  failure_count += check_add_stream(stdout, (enum logger_level)-1, LOGGER_BAD_ARGUMENT, "a level below the first one is refused");
  failure_count += check_add_stream(stdout, (enum logger_level)8, LOGGER_BAD_ARGUMENT, "a level above the last one is refused");
  enum logger_status below = logger_add_stream(stdout, LOGGER_DEBUG, (enum logger_form)-1);
  enum logger_status above = logger_add_stream(stdout, LOGGER_DEBUG, (enum logger_form)2);
  failure_count += unit_test_report("logger_add_stream()", below == LOGGER_BAD_ARGUMENT, "a form below the first one is refused");
  failure_count += unit_test_report("logger_add_stream()", above == LOGGER_BAD_ARGUMENT, "a form above the last one is refused");
  failure_count += check_remove_stream(stdout, LOGGER_NOT_ADDED, "one that was refused isn't there");
  return failure_count + check_remove_stream(NULL, LOGGER_BAD_ARGUMENT, "no stream can't be removed");
}

/**
 * Compare what is in a file, and close it.
 *
 * @param FILE *file
 *   The file; NULL does nothing.
 * @param const char *expected
 *   Its bytes.
 * @param const char *name
 *   Which file it is.
 *
 * @return int
 *   The number of tests that failed.
 */
static int close_file(FILE *file, const char *expected, const char *name) {
  if (file == NULL) {
    return 0;
  }
  size_t length = strlen(expected);
  int failure_count = unit_test_stream_text(name, file, expected, length);
  int close_status = fclose(file);
  return failure_count + unit_test_report(name, close_status == 0, "the file is closed");
}

/**
 * Fill every place with a stream, and take two of them for other streams.
 *
 * @param FILE *const *files
 *   Nine files. None is in the list, and one that couldn't be opened fails a test.
 *
 * @return int
 *   The number of tests that failed.
 */
static int check_places(FILE *const *files) {
  int refused_count = 0;
  for (int i = 0; i < LOGGER_DESTINATION_LIMIT; i++) {
    enum logger_status status = logger_add_stream(files[i], LOGGER_INFO, LOGGER_SHORT);
    refused_count += (status == LOGGER_OK) ? 0 : 1;
  }
  int failure_count = unit_test_report("logger_add_stream()", refused_count == 0, "eight new ones are added");
  failure_count += check_add_stream(files[8], LOGGER_INFO, LOGGER_NO_ROOM, "a ninth one is refused");
  failure_count += check_add_stream(files[7], LOGGER_INFO, LOGGER_ADDED_ALREADY, "one that is there already is refused");
  failure_count += check_add_stream(files[7], (enum logger_level)8, LOGGER_BAD_ARGUMENT, "an unknown level is the answer before all others");
  logger_info("tests", "first");
  failure_count += check_remove_stream(files[0], LOGGER_OK, "the first one is removed");
  failure_count += check_remove_stream(files[0], LOGGER_NOT_ADDED, "one that was removed isn't there");

  // The place that is free now goes to a function first, so the ninth stream finds no room.
  struct receiver receiver = {.answer = true};
  const struct logger_destination destination = receiver_destination(&receiver, LOGGER_INFO);
  failure_count += check_add(&destination, LOGGER_OK, "a function in the place of a stream");
  failure_count += check_add_stream(files[8], LOGGER_INFO, LOGGER_NO_ROOM, "one behind seven others and a function is refused");
  failure_count += check_remove(&destination, LOGGER_OK, "the function in the place of a stream");
  failure_count += check_add_stream(files[8], LOGGER_INFO, LOGGER_OK, "there is room for a new one");
  logger_info("tests", "second");
  return failure_count;
}

/**
 * Add eight streams and more, and look at what each of them got.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_many(void) {
  FILE *files[STREAM_COUNT];
  for (int i = 0; i < STREAM_COUNT; i++) {
    files[i] = tmpfile();
  }
  int failure_count = check_places(files);
  int left_count = 0;
  for (int i = 1; i < STREAM_COUNT; i++) {
    enum logger_status status = logger_remove_stream(files[i]);
    left_count += (status == LOGGER_OK) ? 0 : 1;
  }
  failure_count += unit_test_report("logger_remove_stream()", left_count == 0, "the eight that are left are removed");
  failure_count += close_file(files[0], "Info: first\n", "the stream that was removed after the first message");
  for (int i = 1; i < LOGGER_DESTINATION_LIMIT; i++) {
    char name[40];
    (void)snprintf(name, sizeof(name), "stream %d of those that stayed", i);
    failure_count += close_file(files[i], "Info: first\nInfo: second\n", name);
  }
  return failure_count + close_file(files[8], "Info: second\n", "the stream that came after the first message");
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
static bool write_noon(char *text_out, size_t size) {
  int length = snprintf(text_out, size, "12:00");
  return length == 5;
}

/**
 * Log to two streams with other levels and other forms, with a time and without.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_two_streams(void) {
  FILE *screen = tmpfile();
  FILE *file = tmpfile();
  int failure_count = check_add_stream(screen, LOGGER_WARNING, LOGGER_OK, "one for warnings in the short form");
  enum logger_status status = logger_add_stream(file, LOGGER_INFO, LOGGER_LONG);
  failure_count += unit_test_report("logger_add_stream()", status == LOGGER_OK, "one for everything but details in the long form");
  logger_warning("tests", "no time yet");
  logger_set_time(write_noon);
  logger_warning("tests", "a warning\twith a tab");
  logger_info("tests", "what happens");
  logger_debug("tests", "a detail");
  logger_set_time(NULL);
  logger_error("tests", "no time any more");
  failure_count += check_remove_stream(screen, LOGGER_OK, "the one for warnings");
  failure_count += check_remove_stream(file, LOGGER_OK, "the one for everything but details");
  logger_error("tests", "a message for nobody");
  failure_count += close_file(screen, "Warning: no time yet\nWarning: a warning with a tab\nError: no time any more\n", "warnings in the short form");
  return failure_count + close_file(file, "WARNING tests: no time yet\n12:00 WARNING tests: a warning with a tab\n12:00 INFO tests: what happens\nERROR tests: no time any more\n", "everything but details in the long form");
}

/**
 * What the function of a destination was told when it wanted to change the streams.
 */
struct stream_changer {

  /**
   * What logger_remove_stream() gave for a stream that is there.
   *
   * @var enum logger_status remove_status.
   */
  enum logger_status remove_status;

  /**
   * What logger_add_stream() gave for the same one.
   *
   * @var enum logger_status add_status.
   */
  enum logger_status add_status;

  /**
   * What logger_remove_stream() gave for NULL.
   *
   * @var enum logger_status empty_remove_status.
   */
  enum logger_status empty_remove_status;

  /**
   * What logger_add_stream() gave for NULL.
   *
   * @var enum logger_status empty_add_status.
   */
  enum logger_status empty_add_status;
};

/**
 * Take a message, and try to change the streams.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The struct stream_changer.
 *
 * @return bool
 *   true.
 */
static bool change_streams(const struct logger_message *message, void *context) {
  struct stream_changer *changer = context;
  (void)message;
  changer->remove_status = logger_remove_stream(stdin);
  changer->add_status = logger_add_stream(stdin, LOGGER_INFO, LOGGER_SHORT);
  changer->empty_remove_status = logger_remove_stream(NULL);
  changer->empty_add_status = logger_add_stream(NULL, LOGGER_INFO, LOGGER_SHORT);
  return true;
}

/**
 * Change the streams from inside the function of a destination. Both calls are refused.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_calls_from_inside(void) {
  struct stream_changer changer = {.remove_status = LOGGER_OK, .add_status = LOGGER_OK};
  const struct logger_destination destination = {.write_message = change_streams, .context = &changer, .lowest_level = LOGGER_NOTICE};

  // Nobody writes to stdin: it takes emergencies only.
  int failure_count = check_add_stream(stdin, LOGGER_EMERGENCY, LOGGER_OK, "a stream that the function wants to remove");
  failure_count += check_add(&destination, LOGGER_OK, "a function that changes the streams");
  logger_log(LOGGER_NOTICE, "tests", "a text");
  failure_count += unit_test_report("a function that changes the streams", changer.remove_status == LOGGER_INSIDE_A_MESSAGE, "it can't remove one");
  failure_count += unit_test_report("a function that changes the streams", changer.add_status == LOGGER_INSIDE_A_MESSAGE, "it can't add one");
  failure_count += unit_test_report("a function that changes the streams", changer.empty_remove_status == LOGGER_INSIDE_A_MESSAGE, "removing NULL has the same answer");
  failure_count += unit_test_report("a function that changes the streams", changer.empty_add_status == LOGGER_INSIDE_A_MESSAGE, "adding NULL has the same answer");
  failure_count += check_remove(&destination, LOGGER_OK, "the function that changes the streams");
  return failure_count + check_remove_stream(stdin, LOGGER_OK, "the program can remove it after the message");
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
 * @param FILE *full
 *   The stream.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   The number of tests that failed.
 */
static int check_full_disk(FILE *full, const char *name) {
  struct receiver receiver = {.answer = true};
  struct logger_destination second = receiver_destination(&receiver, LOGGER_INFO);
  int failure_count = check_add_stream(full, LOGGER_INFO, LOGGER_OK, name);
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
  return failure_count + check_remove_stream(full, LOGGER_OK, name);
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
  FILE *full = unit_test_open_full_disk();
  if (full == NULL) {
    return unit_test_report(name, 0, "/dev/full is there");
  }
  int buffer_status = setvbuf(full, NULL, mode, BUFSIZ);
  int failure_count = unit_test_report(name, buffer_status == 0, "the stream is buffered as asked");
  failure_count += check_full_disk(full, name);

  // Its last lines may still wait for the full disk.
  (void)fclose(full);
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
  FILE *stream = fopen("/dev/null", "w");
  if (stream == NULL) {
    return unit_test_report("an old error", 0, "/dev/null is there");
  }

  // Reading from a stream that can only write fails, and sets the mark.
  int letter = fgetc(stream);
  bool has_error = (ferror(stream) != 0);
  int failure_count = unit_test_report("an old error", letter == EOF && has_error, "the stream has failed once");
  failure_count += check_add_stream(stream, LOGGER_INFO, LOGGER_OK, "a stream with an old error");
  size_t lost_count = count_lost(LOGGER_INFO);
  failure_count += unit_test_report("an old error", lost_count == 0, "a message after it isn't lost");
  failure_count += check_remove_stream(stream, LOGGER_OK, "the stream with an old error");
  int close_status = fclose(stream);
  return failure_count + unit_test_report("an old error", close_status == 0, "the stream is closed");
}

/** {@inheritdoc} */
int run_stream_unit_tests(void) {
  int failure_count = test_refused_streams();
  failure_count += test_many();
  failure_count += test_two_streams();
  failure_count += test_calls_from_inside();
  failure_count += test_full_disk(_IOFBF, "a full disk, and a stream with a buffer");
  failure_count += test_full_disk(_IONBF, "a full disk, and a stream without one");
  failure_count += test_old_error();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
