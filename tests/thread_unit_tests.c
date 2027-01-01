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
 * @file thread_unit_tests.c
 * @brief The tests with several threads at once.
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <threads.h>
#include <test.h>
#include <test_files.h>
#include <test_threads.h>
#include "../include/logger.h"
#include "../include/logger_rule_exceptions.h"
#include "../include/logger_status_codes.h"
#include "logger_checks.h"
#include "thread_unit_tests.h"

/**
 * The threads.
 */
#define THREAD_COUNT 8

/**
 * The messages of each thread for a destination that loses them.
 */
#define MESSAGE_COUNT 5000

/**
 * The lines of each thread in a file.
 */
#define LINE_COUNT 1000

/**
 * Two threads that meet inside a destination.
 */
struct meeting {

  /**
   * How many messages came.
   *
   * @var atomic_size_t message_count.
   */
  atomic_size_t message_count;

  /**
   * True once the second thread has logged its message.
   *
   * @var atomic_bool is_second_done.
   */
  atomic_bool is_second_done;
};

/**
 * Take a message. The first one stays here until the other thread has logged its own.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The struct meeting.
 *
 * @return bool
 *   true. false for the first message when the other thread never logged.
 */
static bool wait_for_second(const struct logger_message *message, void *context) {
  struct meeting *meeting = context;
  (void)message;
  size_t count_before = atomic_fetch_add(&meeting->message_count, 1);
  if (count_before > 0) {
    return true;
  }
  return unit_test_is_set(&meeting->is_second_done);
}

/**
 * Log the message of the first thread.
 *
 * @param void *argument
 *   Not used.
 *
 * @return int
 *   0.
 */
static int log_first(void *argument) {
  (void)argument;
  logger_log(LOGGER_INFO, "tests", "a text");
  return 0;
}

/**
 * Log while another thread is inside the destination.
 *
 * @param struct meeting *meeting
 *   The context of the destination.
 *
 * @return bool
 *   true when the other thread was there, and has ended; otherwise false.
 */
static bool meet_first(struct meeting *meeting) {
  thrd_t first;
  int start_status = thrd_create(&first, log_first, NULL);
  if (start_status != thrd_success) {
    return false;
  }
  bool is_first_inside = unit_test_has_reached(&meeting->message_count, 1);
  logger_log(LOGGER_INFO, "tests", "a text");
  atomic_store(&meeting->is_second_done, true);
  int join_status = thrd_join(first, NULL);
  return is_first_inside && join_status == thrd_success;
}

/**
 * Let two threads meet inside a destination. That must not look as if the destination
 * itself had logged.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_meeting(void) {
  struct meeting meeting = {.message_count = 0, .is_second_done = false};
  const struct logger_destination destination = {.write_message = wait_for_second, .context = &meeting, .lowest_level = LOGGER_INFO};
  size_t failure_count = check_add(&destination, LOGGER_OK, "a destination where two threads meet");
  size_t lost_before = logger_lost_count();
  bool have_met = meet_first(&meeting);
  size_t lost_count = logger_lost_count() - lost_before;
  size_t message_count = atomic_load(&meeting.message_count);
  failure_count += unit_test_report("two threads", "one is inside the destination while the other one logs", have_met);
  failure_count += unit_test_report("two threads", "a message arrives while another thread is inside the destination", message_count == 2 && lost_count == 0);
  return failure_count + check_remove(&destination, LOGGER_OK, "the destination where two threads meet");
}

/**
 * Run a function on all threads at the same time, and wait for them.
 *
 * @param unit_test_thread_function function
 *   The function. It gets the number of its thread, an int.
 *
 * @return size_t
 *   How many threads couldn't start.
 */
static size_t run_on_all_threads(unit_test_thread_function function) {
  int numbers[THREAD_COUNT];
  void *arguments[THREAD_COUNT];
  for (int i = 0; i < THREAD_COUNT; i++) {
    numbers[i] = i;
    arguments[i] = &numbers[i];
  }
  return unit_test_run_threads(function, arguments, THREAD_COUNT);
}

/**
 * Count a message, and lose it.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The count, an atomic_int.
 *
 * @return bool
 *   false.
 */
static bool count_and_lose(const struct logger_message *message, void *context) {
  atomic_int *message_count = context;
  (void)message;
  atomic_fetch_add(message_count, 1);
  return false;
}

/**
 * Log the messages of one thread.
 *
 * @param void *argument
 *   Not used.
 *
 * @return size_t
 *   0: the thread makes no check of its own.
 */
static size_t log_messages(void *argument) {
  (void)argument;
  for (int i = 0; i < MESSAGE_COUNT; i++) {
    logger_log(LOGGER_INFO, "tests", "a text");
  }
  return 0;
}

/**
 * Lose messages on eight threads at once.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_lost_count(void) {
  atomic_int message_count = 0;
  struct logger_destination destination = {count_and_lose, &message_count, LOGGER_INFO};
  size_t failure_count = check_add(&destination, LOGGER_OK, "a destination that loses everything");
  size_t lost_before = logger_lost_count();
  size_t failed_count = run_on_all_threads(log_messages);
  size_t lost_count = logger_lost_count() - lost_before;
  int got_count = atomic_load(&message_count);
  failure_count += unit_test_report("eight threads", "all of them run at once", failed_count == 0);
  failure_count += unit_test_report("eight threads", "each of 40000 messages arrives", got_count == THREAD_COUNT * MESSAGE_COUNT);
  failure_count += unit_test_report("eight threads", "each lost one is counted", lost_count == THREAD_COUNT * MESSAGE_COUNT);
  return failure_count + check_remove(&destination, LOGGER_OK, "the destination that loses everything");
}

/**
 * Log the lines of one thread, each with its number.
 *
 * @param void *argument
 *   The number of the thread, an int.
 *
 * @return size_t
 *   0: the thread makes no check of its own.
 */
static size_t log_lines(void *argument) {
  const int *number = argument;
  for (int i = 0; i < LINE_COUNT; i++) {
    logger_log_text(LOGGER_INFO, "tests", "line %d of thread %d.", i, *number);
  }
  return 0;
}

/**
 * Find the thread whose next line this is.
 *
 * @param const char *line
 *   The line, with its line feed.
 * @param const int *next_lines
 *   The number of the next line of each thread.
 *
 * @return int
 *   The number of the thread, or THREAD_COUNT when the line isn't the next one of
 *   any of them.
 */
static int find_thread(const char *line, const int *next_lines) {
  for (int i = 0; i < THREAD_COUNT; i++) {
    // At most 53 bytes, with two numbers of 11 characters.
    char expected[80];
    (void)snprintf(expected, sizeof(expected), "Info: line %d of thread %d.\n", next_lines[i], i);
    int difference = strcmp(line, expected);
    if (difference == 0) {
      return i;
    }
  }
  return THREAD_COUNT;
}

/**
 * Read the lines of all threads. Each one has to be whole, and those of a thread
 * have to stand in their order.
 *
 * @param FILE *stream
 *   The file, at its start.
 *
 * @return int
 *   How many lines are as they have to be.
 */
static int count_right_lines(FILE *stream) {
  int next_lines[THREAD_COUNT] = {0};
  int right_count = 0;
  char line[200];
  while (fgets(line, sizeof(line), stream) != NULL) {
    int thread = find_thread(line, next_lines);
    if (thread < THREAD_COUNT) {
      right_count++;
      next_lines[thread]++;
    }
  }
  return right_count;
}

/**
 * Let eight threads write their lines to one stream.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *name
 *   Where it leads.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_lines_of_all_threads(FILE *stream, const char *name) {
  size_t failure_count = check_add_stream(stream, LOGGER_INFO, LOGGER_OK, name);
  size_t failed_count = run_on_all_threads(log_lines);
  failure_count += unit_test_report(name, "all of them write at once", failed_count == 0);
  return failure_count + check_remove_stream(stream, LOGGER_OK, name);
}

/**
 * Let eight threads write to one file.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_one_file(void) {
  FILE *file = tmpfile();
  if (file == NULL) {
    return unit_test_report("eight threads", "a file for their lines", false);
  }
  size_t failure_count = check_lines_of_all_threads(file, "eight threads and one file");
  int seek_status = fseek(file, 0, SEEK_SET);
  int right_count = count_right_lines(file);
  int close_status = fclose(file);
  return failure_count + unit_test_report("eight threads", "each of 8000 lines is whole, and in its order", seek_status == 0 && close_status == 0 && right_count == THREAD_COUNT * LINE_COUNT);
}

/**
 * Let eight threads write to a disk that is full, through a stream without a buffer.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_full_disk_on_threads(void) {
  FILE *full = unit_test_open_full_disk();
  if (full == NULL) {
    return unit_test_report("eight threads", "/dev/full is there", false);
  }
  int buffer_status = setvbuf(full, NULL, _IONBF, 0);
  size_t lost_before = logger_lost_count();
  size_t failure_count = check_lines_of_all_threads(full, "eight threads and a full disk");
  size_t lost_count = logger_lost_count() - lost_before;

  // Without a buffer nothing is left to write.
  int close_status = fclose(full);
  failure_count += unit_test_report("eight threads", "the stream has no buffer, and is closed", buffer_status == 0 && close_status == 0);
  return failure_count + unit_test_report("eight threads", "each of 8000 lines that a full disk loses is counted", lost_count == THREAD_COUNT * LINE_COUNT);
}

/** {@inheritdoc} */
size_t run_thread_unit_tests(void) {
  size_t failure_count = test_meeting();
  failure_count += test_lost_count();
  failure_count += test_one_file();
  failure_count += test_full_disk_on_threads();
  return failure_count;
}
