#include <stdatomic.h>
#include <stdlib.h>
#include <threads.h>
#include "../include/logger.h"
#include "report.h"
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
    logger_log(LOGGER_INFO, "tests", "a text", 6);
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
  logger_log(LOGGER_INFO, "tests", "a text", 6);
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
  int add_status = logger_add(&destination);
  int start_status = thrd_create(&first, log_one, NULL);
  if (add_status != 0 || start_status != thrd_success) {
    logger_remove(&destination);
    return report_check("two threads", 0, "a destination and a thread");
  }
  while (atomic_load(&meeting.message_count) == 0) {
    thrd_yield();
  }
  size_t lost_before = logger_lost_count();
  logger_log(LOGGER_INFO, "tests", "a text", 6);
  size_t lost_count = logger_lost_count() - lost_before;
  atomic_store(&meeting.is_second_done, 1);
  thrd_join(first, NULL);
  int message_count = atomic_load(&meeting.message_count);
  logger_remove(&destination);
  return report_check("two threads", message_count == 2 && lost_count == 0, "a message arrives while another thread is inside the destination");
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
  int add_status = logger_add(&destination);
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
  logger_remove(&destination);
  int failure_count = report_check("eight threads", add_status == 0 && started_count == THREAD_COUNT, "all of them start");
  failure_count += report_check("eight threads", got_count == THREAD_COUNT * MESSAGE_COUNT, "each of 40000 messages arrives");
  failure_count += report_check("eight threads", lost_count == THREAD_COUNT * MESSAGE_COUNT, "each lost one is counted");
  return failure_count;
}

/** {@inheritdoc} */
int run_thread_unit_tests(void) {
  int failure_count = test_meeting();
  failure_count += test_many_threads();
  if (failure_count > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
