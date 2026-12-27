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
#include "receiver.h"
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
   * @var atomic_int message_count.
   */
  atomic_int message_count;

  /**
   * 1 once the first thread has logged its message.
   *
   * @var atomic_int is_first_done.
   */
  atomic_int is_first_done;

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
 * Log the message of the first thread.
 *
 * @param void *argument
 *   The struct meeting.
 *
 * @return int
 *   0.
 */
static int log_first(void *argument) {
  struct meeting *meeting = argument;
  logger_log(LOGGER_INFO, "tests", "a text");
  atomic_store(&meeting->is_first_done, 1);
  return 0;
}

/**
 * Wait until the first thread is inside the destination, or done: its message may have
 * gone nowhere.
 *
 * @param struct meeting *meeting
 *   The meeting.
 */
static void wait_for_first(struct meeting *meeting) {
  while (atomic_load(&meeting->message_count) == 0 && atomic_load(&meeting->is_first_done) == 0) {
    thrd_yield();
  }
}

/**
 * Log while another thread is inside the destination.
 *
 * @param struct meeting *meeting
 *   The context of the destination.
 *
 * @return size_t
 *   How many messages got lost. 1 also when the other thread can't start.
 */
static size_t count_lost_at_meeting(struct meeting *meeting) {
  thrd_t first;
  int start_status = thrd_create(&first, log_first, meeting);
  if (start_status != thrd_success) {
    return 1;
  }
  wait_for_first(meeting);
  size_t lost_count = count_lost(LOGGER_INFO);
  atomic_store(&meeting->is_second_done, 1);
  int join_status = thrd_join(first, NULL);
  return (join_status == thrd_success) ? lost_count : 1;
}

/**
 * Let two threads meet inside a destination. That must not look as if the destination
 * itself had logged.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_meeting(void) {
  struct meeting meeting = {.message_count = 0, .is_first_done = 0, .is_second_done = 0};
  struct logger_destination destination = {wait_for_second, &meeting, LOGGER_INFO};
  int failure_count = check_add(&destination, 0, "a destination where two threads meet");
  size_t lost_count = count_lost_at_meeting(&meeting);
  int message_count = atomic_load(&meeting.message_count);
  failure_count += unit_test_report("two threads", message_count == 2 && lost_count == 0, "a message arrives while another thread is inside the destination");
  return failure_count + check_remove(&destination, 0, "the destination where two threads meet");
}

/**
 * How many threads are ready.
 */
static atomic_int ready_count = 0;

/**
 * Wait until all threads are there. One thread alone would be done before the next one
 * starts.
 */
static void wait_for_all_threads(void) {
  atomic_fetch_add(&ready_count, 1);
  while (atomic_load(&ready_count) < THREAD_COUNT) {
    thrd_yield();
  }
}

/**
 * Start all threads, up to the first one that fails.
 *
 * @param thrd_start_t function
 *   What each one runs.
 * @param thrd_t *threads
 *   Receives the threads.
 * @param int *numbers
 *   Receives what each one gets: its number. It has to stay until they end.
 *
 * @return int
 *   How many started.
 */
static int start_threads(thrd_start_t function, thrd_t *threads, int *numbers) {
  for (int i = 0; i < THREAD_COUNT; i++) {
    numbers[i] = i;
    int status = thrd_create(&threads[i], function, &numbers[i]);
    if (status != thrd_success) {
      return i;
    }
  }
  return THREAD_COUNT;
}

/**
 * Run a function on all threads at the same time, and wait for them.
 *
 * @param thrd_start_t function
 *   The function. It gets the number of its thread, an int, and calls
 *   wait_for_all_threads().
 *
 * @return int
 *   0 when every thread ran to its end; otherwise 1.
 */
static int run_on_all_threads(thrd_start_t function) {
  thrd_t threads[THREAD_COUNT];
  int numbers[THREAD_COUNT];
  atomic_store(&ready_count, 0);
  int started_count = start_threads(function, threads, numbers);

  // The others must not wait for a thread that never started.
  atomic_fetch_add(&ready_count, THREAD_COUNT - started_count);
  int joined_count = 0;
  for (int i = 0; i < started_count; i++) {
    int status = thrd_join(threads[i], NULL);
    if (status == thrd_success) {
      joined_count++;
    }
  }
  return (joined_count == THREAD_COUNT) ? 0 : 1;
}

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
  wait_for_all_threads();
  for (int i = 0; i < MESSAGE_COUNT; i++) {
    logger_log(LOGGER_INFO, "tests", "a text");
  }
  return 0;
}

/**
 * Lose messages on eight threads at once.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_lost_count(void) {
  atomic_int message_count = 0;
  struct logger_destination destination = {count_and_lose, &message_count, LOGGER_INFO};
  int failure_count = check_add(&destination, 0, "a destination that loses everything");
  size_t lost_before = logger_lost_count();
  int run_status = run_on_all_threads(log_messages);
  size_t lost_count = logger_lost_count() - lost_before;
  int got_count = atomic_load(&message_count);
  failure_count += unit_test_report("eight threads", run_status == 0, "all of them run at once");
  failure_count += unit_test_report("eight threads", got_count == THREAD_COUNT * MESSAGE_COUNT, "each of 40000 messages arrives");
  failure_count += unit_test_report("eight threads", lost_count == THREAD_COUNT * MESSAGE_COUNT, "each lost one is counted");
  return failure_count + check_remove(&destination, 0, "the destination that loses everything");
}

/**
 * Log the lines of one thread, each with its number.
 *
 * @param void *argument
 *   The number of the thread, an int.
 *
 * @return int
 *   0.
 */
static int log_lines(void *argument) {
  const int *number = argument;
  wait_for_all_threads();
  for (int i = 0; i < LINE_COUNT; i++) {
    char text[80];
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
 * Let eight threads write their lines to one stream.
 *
 * @param struct logger_stream *target
 *   The stream.
 * @param const char *name
 *   Where it leads.
 *
 * @return int
 *   The number of tests that failed.
 */
static int check_lines_of_all_threads(struct logger_stream *target, const char *name) {
  struct logger_destination destination = logger_stream_destination(target, LOGGER_INFO);
  int failure_count = check_add(&destination, 0, name);
  int run_status = run_on_all_threads(log_lines);
  failure_count += unit_test_report(name, run_status == 0, "all of them write at once");
  return failure_count + check_remove(&destination, 0, name);
}

/**
 * Let eight threads write to one file.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_one_file(void) {
  struct logger_stream target = {tmpfile(), LOGGER_LONG, NULL};
  if (target.stream == NULL) {
    return unit_test_report("eight threads", 0, "a file for their lines");
  }
  int failure_count = check_lines_of_all_threads(&target, "eight threads and one file");
  int seek_status = fseek(target.stream, 0, SEEK_SET);
  int right_count = count_right_lines(target.stream);
  int close_status = fclose(target.stream);
  return failure_count + unit_test_report("eight threads", seek_status == 0 && close_status == 0 && right_count == THREAD_COUNT * LINE_COUNT, "each of 8000 lines is whole, and in its order");
}

/**
 * Let eight threads write to a disk that is full, through a stream without a buffer.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_full_disk_on_threads(void) {
  struct logger_stream target = {unit_test_open_full_disk(), LOGGER_LONG, NULL};
  if (target.stream == NULL) {
    return unit_test_report("eight threads", 0, "/dev/full is there");
  }
  int buffer_status = setvbuf(target.stream, NULL, _IONBF, 0);
  size_t lost_before = logger_lost_count();
  int failure_count = check_lines_of_all_threads(&target, "eight threads and a full disk");
  size_t lost_count = logger_lost_count() - lost_before;

  // Without a buffer nothing is left to write.
  int close_status = fclose(target.stream);
  failure_count += unit_test_report("eight threads", buffer_status == 0 && close_status == 0, "the stream has no buffer, and is closed");
  return failure_count + unit_test_report("eight threads", lost_count == THREAD_COUNT * LINE_COUNT, "each of 8000 lines that a full disk loses is counted");
}

/** {@inheritdoc} */
int run_thread_unit_tests(void) {
  int failure_count = test_meeting();
  failure_count += test_lost_count();
  failure_count += test_one_file();
  failure_count += test_full_disk_on_threads();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
