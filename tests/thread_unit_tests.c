/**
 * @file thread_unit_tests.c
 * @brief The tests with several threads at once.
 */

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <test.h>
#include "../include/logger.h"
#include "thread_unit_tests.h"

/**
 * The threads.
 */
#define THREAD_COUNT 8

/**
 * The messages of each thread.
 */
#define MESSAGE_COUNT 5000

/**
 * The lines of each thread in a file.
 */
#define LINE_COUNT 1000

/**
 * Count a message, and lose it.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The count, an atomic_int.
 *
 * @return int
 *   1.
 */
static int count_and_lose(const struct logger_message *message, void *context) {
  atomic_int *message_count = context;
  (void)message;
  atomic_fetch_add(message_count, 1);
  return 1;
}

/**
 * Log the messages of one thread.
 *
 * @param void *argument
 *   Not used.
 *
 * @return int
 *   0.
 */
static int log_messages(void *argument) {
  (void)argument;
  for (int i = 0; i < MESSAGE_COUNT; i++) {
    logger_log(LOGGER_INFO, "tests", "a text");
  }
  return 0;
}

/**
 * Two threads that meet inside a destination.
 */
struct meeting {

  /**
   * How many messages came.
   *
   * @var atomic_int message_count.
   */
  atomic_int message_count;

  /**
   * 1 once the second thread has logged its message.
   *
   * @var atomic_int is_second_done.
   */
  atomic_int is_second_done;
};

/**
 * Take a message. The first one stays here until the other thread has logged its
 * own.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The struct meeting.
 *
 * @return int
 *   0.
 */
static int wait_for_second(const struct logger_message *message, void *context) {
  struct meeting *meeting = context;
  (void)message;
  int count_before = atomic_fetch_add(&meeting->message_count, 1);
  while (count_before == 0 && atomic_load(&meeting->is_second_done) == 0) {
    thrd_yield();
  }
  return 0;
}

/**
 * Log one message.
 *
 * @param void *argument
 *   Not used.
 *
 * @return int
 *   0.
 */
static int log_one(void *argument) {
  (void)argument;
  logger_log(LOGGER_INFO, "tests", "a text");
  return 0;
}

/**
 * Log while another thread is inside the destination. That must not look as if
 * the destination itself had logged.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_meeting(void) {
  struct meeting meeting = {.message_count = 0, .is_second_done = 0};
  struct logger_destination destination = {wait_for_second, &meeting, LOGGER_INFO};
  thrd_t first;
  int add_status = logger_add_destination(&destination);
  int start_status = thrd_create(&first, log_one, NULL);
  if (add_status != 0 || start_status != thrd_success) {
    logger_remove_destination(&destination);
    return unit_test_report("two threads", 0, "a destination and a thread");
  }
  while (atomic_load(&meeting.message_count) == 0) {
    thrd_yield();
  }
  size_t lost_before = logger_lost_count();
  logger_log(LOGGER_INFO, "tests", "a text");
  size_t lost_count = logger_lost_count() - lost_before;
  atomic_store(&meeting.is_second_done, 1);
  thrd_join(first, NULL);
  int message_count = atomic_load(&meeting.message_count);
  logger_remove_destination(&destination);
  return unit_test_report("two threads", message_count == 2 && lost_count == 0, "a message arrives while another thread is inside the destination");
}

/**
 * Log on eight threads at once.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_many_threads(void) {
  atomic_int message_count = 0;
  struct logger_destination destination = {count_and_lose, &message_count, LOGGER_INFO};
  int add_status = logger_add_destination(&destination);
  size_t lost_before = logger_lost_count();
  thrd_t threads[THREAD_COUNT];
  int started_count = 0;
  for (int i = 0; i < THREAD_COUNT; i++) {
    int status = thrd_create(&threads[i], log_messages, NULL);
    if (status != thrd_success) {
      break;
    }
    started_count++;
  }
  for (int i = 0; i < started_count; i++) {
    thrd_join(threads[i], NULL);
  }
  size_t lost_count = logger_lost_count() - lost_before;
  int got_count = atomic_load(&message_count);
  logger_remove_destination(&destination);
  int failure_count = unit_test_report("eight threads", add_status == 0 && started_count == THREAD_COUNT, "all of them start");
  failure_count += unit_test_report("eight threads", got_count == THREAD_COUNT * MESSAGE_COUNT, "each of 40000 messages arrives");
  failure_count += unit_test_report("eight threads", lost_count == THREAD_COUNT * MESSAGE_COUNT, "each lost one is counted");
  return failure_count;
}

/**
 * How many threads are ready to log their lines.
 */
static atomic_int ready_count = 0;

/**
 * Log the lines of one thread, each with its number, once all threads are there.
 * One thread alone would be done before the next one starts.
 *
 * @param void *argument
 *   The number of the thread, an int.
 *
 * @return int
 *   0.
 */
static int log_lines(void *argument) {
  const int *number = argument;
  char text[80];
  atomic_fetch_add(&ready_count, 1);
  while (atomic_load(&ready_count) < THREAD_COUNT) {
    thrd_yield();
  }
  for (int i = 0; i < LINE_COUNT; i++) {
    int length = snprintf(text, sizeof(text), "line %d of thread %d.", i, *number);
    logger_log_formatted(LOGGER_INFO, "tests", text, length);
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
    (void)snprintf(expected, sizeof(expected), "INFO tests: line %d of thread %d.\n", next_lines[i], i);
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
 * Let eight threads log their lines at the same time, and wait for all of them.
 *
 * @return int
 *   How many threads started.
 */
static int log_on_all_threads(void) {
  thrd_t threads[THREAD_COUNT];
  int numbers[THREAD_COUNT];
  int started_count = 0;
  atomic_store(&ready_count, 0);
  for (int i = 0; i < THREAD_COUNT; i++) {
    numbers[i] = i;
    int status = thrd_create(&threads[i], log_lines, &numbers[i]);
    if (status != thrd_success) {
      break;
    }
    started_count++;
  }

  // The others must not wait for a thread that never started.
  atomic_fetch_add(&ready_count, THREAD_COUNT - started_count);
  for (int i = 0; i < started_count; i++) {
    thrd_join(threads[i], NULL);
  }
  return started_count;
}

/**
 * Let eight threads write to one file.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_one_file(void) {
  struct logger_stream target = {NULL, LOGGER_LONG, NULL};
  target.stream = tmpfile();
  if (target.stream == NULL) {
    return unit_test_report("eight threads", 0, "a file for their lines");
  }
  struct logger_destination destination = logger_stream_destination(&target, LOGGER_INFO);
  int add_status = logger_add_destination(&destination);
  int started_count = log_on_all_threads();
  logger_remove_destination(&destination);
  rewind(target.stream);
  int right_count = count_right_lines(target.stream);
  fclose(target.stream);
  int has_started = add_status == 0 && started_count == THREAD_COUNT;
  return unit_test_report("eight threads", has_started && right_count == THREAD_COUNT * LINE_COUNT, "each of 8000 lines is whole, and in its order");
}

/**
 * Let eight threads write to a disk that is full, through a stream without a
 * buffer.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_full_disk_on_threads(void) {
  struct logger_stream target = {NULL, LOGGER_LONG, NULL};
  target.stream = unit_test_open_full_disk();
  if (target.stream == NULL) {
    return unit_test_report("eight threads", 0, "/dev/full is there");
  }
  int buffer_status = setvbuf(target.stream, NULL, _IONBF, 0);
  struct logger_destination destination = logger_stream_destination(&target, LOGGER_INFO);
  int add_status = logger_add_destination(&destination);
  size_t lost_before = logger_lost_count();
  int started_count = log_on_all_threads();
  size_t lost_count = logger_lost_count() - lost_before;
  logger_remove_destination(&destination);
  fclose(target.stream);
  int has_started = buffer_status == 0 && add_status == 0 && started_count == THREAD_COUNT;
  return unit_test_report("eight threads", has_started && lost_count == THREAD_COUNT * LINE_COUNT, "each of 8000 lines that a full disk loses is counted");
}

/** {@inheritdoc} */
int run_thread_unit_tests(void) {
  int failure_count = test_meeting();
  failure_count += test_many_threads();
  failure_count += test_one_file();
  failure_count += test_full_disk_on_threads();
  if (failure_count > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
