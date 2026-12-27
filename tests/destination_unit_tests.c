/**
 * @file destination_unit_tests.c
 * @brief The tests of the list of destinations, and of destinations that fail, log or change the list.
 */

#include <stdlib.h>
#include <test.h>
#include "../include/logger.h"
#include "destination_unit_tests.h"
#include "recorder.h"

/**
 * One destination more than the logger takes.
 */
#define DESTINATION_COUNT (LOGGER_DESTINATION_LIMIT + 1)

/**
 * Check what logger_add_destination() gives for a destination.
 *
 * @param const struct logger_destination *destination
 *   The destination, or NULL.
 * @param int expected_status
 *   0 when it has to be added, or 1 when it has to be refused.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   0 when it was so; otherwise 1.
 */
static int check_add(const struct logger_destination *destination, int expected_status, const char *name) {
  int status = logger_add_destination(destination);
  return unit_test_report("logger_add_destination()", status == expected_status, name);
}

/**
 * Check what logger_remove_destination() gives for a destination.
 *
 * @param const struct logger_destination *destination
 *   The destination, or NULL.
 * @param int expected_status
 *   0 when it has to be removed, or 1 when it isn't there.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   0 when it was so; otherwise 1.
 */
static int check_remove(const struct logger_destination *destination, int expected_status, const char *name) {
  int status = logger_remove_destination(destination);
  return unit_test_report("logger_remove_destination()", status == expected_status, name);
}

/**
 * Log one message, and check which recorders get it, and in which order.
 *
 * @param struct recorder *recorders
 *   DESTINATION_COUNT recorders.
 * @param const char *expected
 *   One letter for each: 'x' when it has to get the message, '-' when not.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   0 when it was so; otherwise 1.
 */
static int check_receivers(struct recorder *recorders, const char *expected, const char *name) {
  logger_log(LOGGER_ERROR, "tests", "a text");
  int wrong_count = 0;
  int last_turn = 0;
  for (int i = 0; i < DESTINATION_COUNT; i++) {
    int is_expected = expected[i] == 'x';
    if (recorders[i].message_count != is_expected) {
      wrong_count++;
    }
    if (is_expected == 1 && recorders[i].turn <= last_turn) {
      wrong_count++;
    }
    if (is_expected == 1) {
      last_turn = recorders[i].turn;
    }
    recorders[i].message_count = 0;
  }
  return unit_test_report("who gets a message", wrong_count == 0, name);
}

/**
 * Add the destinations that are refused: each one lacks one thing.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_refused(void) {
  struct recorder recorder = {.answer = 0};
  struct logger_destination without_function = {NULL, &recorder, LOGGER_DEBUG};
  struct logger_destination below = {record_message, &recorder, (enum logger_level)-1};
  struct logger_destination above = {record_message, &recorder, (enum logger_level)8};
  int failure_count = check_add(NULL, 1, "NULL is refused");
  failure_count += check_add(&without_function, 1, "a destination without a function is refused");
  failure_count += check_add(&below, 1, "a level below the first one is refused");
  failure_count += check_add(&above, 1, "a level above the last one is refused");
  failure_count += check_remove(&without_function, 1, "one that was refused isn't there");
  failure_count += check_remove(NULL, 1, "NULL isn't there");
  return failure_count;
}

/**
 * Fill the logger with destinations, and take some out.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_many(void) {
  struct recorder recorders[DESTINATION_COUNT] = {{.answer = 0}};
  struct logger_destination destinations[DESTINATION_COUNT];
  int failure_count = 0;
  for (int i = 0; i < DESTINATION_COUNT; i++) {
    struct logger_destination destination = {record_message, &recorders[i], LOGGER_DEBUG};
    destinations[i] = destination;
  }
  for (int i = 0; i < LOGGER_DESTINATION_LIMIT - 1; i++) {
    failure_count += check_add(&destinations[i], 0, "a new one is added");
  }
  failure_count += check_add(&destinations[2], 1, "one that is there already is refused");
  failure_count += check_add(&destinations[7], 0, "the eighth one is added");
  failure_count += check_add(&destinations[8], 1, "a ninth one is refused");
  failure_count += check_receivers(recorders, "xxxxxxxx-", "all eight, in the order in which they were added");
  failure_count += check_remove(&destinations[0], 0, "the first one is removed");
  failure_count += check_remove(&destinations[3], 0, "one in the middle is removed");
  failure_count += check_remove(&destinations[7], 0, "the last one is removed");
  failure_count += check_remove(&destinations[3], 1, "one that was removed isn't there");
  failure_count += check_receivers(recorders, "-xx-xxx--", "the five that are left, in their order");
  failure_count += check_add(&destinations[8], 0, "there is room for a new one");
  failure_count += check_receivers(recorders, "-xx-xxx-x", "the new one is the last");
  for (int i = 0; i < DESTINATION_COUNT; i++) {
    logger_remove_destination(&destinations[i]);
  }
  failure_count += check_receivers(recorders, "---------", "nobody, after all were removed");
  return failure_count;
}

/**
 * Let two of three destinations fail. The second one takes only errors.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_failing(void) {
  struct recorder first = {.answer = 1};
  struct recorder second = {.answer = 1};
  struct recorder third = {.answer = 0};
  struct logger_destination failing = {record_message, &first, LOGGER_DEBUG};
  struct logger_destination silent = {record_message, &second, LOGGER_ERROR};
  struct logger_destination working = {record_message, &third, LOGGER_DEBUG};
  int add_status = logger_add_destination(&failing);
  add_status += logger_add_destination(&silent);
  add_status += logger_add_destination(&working);
  size_t lost_before = logger_lost_count();
  logger_log(LOGGER_WARNING, "tests", "a text");
  size_t lost_once = logger_lost_count() - lost_before;
  logger_log(LOGGER_ERROR, "tests", "a text");
  size_t lost_twice = logger_lost_count() - lost_before;
  logger_remove_destination(&failing);
  logger_remove_destination(&working);
  logger_remove_destination(&silent);
  int failure_count = unit_test_report("logger_add_destination()", add_status == 0, "three destinations");
  failure_count += unit_test_report("a destination that fails", third.message_count == 2, "one that comes later still gets every message");
  failure_count += unit_test_report("a destination that fails", lost_once == 1, "a message that one of them loses counts once");
  failure_count += unit_test_report("a destination that fails", lost_twice == 3, "a message that two of them lose counts twice");
  return failure_count;
}

/**
 * Take a message, and log two more: one that would come back here, and one that
 * nobody wants.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   How often the function was called, an int.
 *
 * @return int
 *   0.
 */
static int log_again(const struct logger_message *message, void *context) {
  int *call_count = context;
  (void)message;
  (*call_count)++;
  logger_log(LOGGER_ERROR, "tests", "a message about a message");
  logger_log(LOGGER_DEBUG, "tests", "a message for nobody");
  return 0;
}

/**
 * Let a destination log. Without a guard it would call itself until the stack is
 * full.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_logging_destination(void) {
  int call_count = 0;
  struct logger_destination destination = {log_again, &call_count, LOGGER_WARNING};
  int add_status = logger_add_destination(&destination);
  size_t lost_before = logger_lost_count();
  logger_log(LOGGER_WARNING, "tests", "a text");
  logger_log(LOGGER_WARNING, "tests", "another text");
  size_t lost_count = logger_lost_count() - lost_before;
  logger_remove_destination(&destination);
  int failure_count = unit_test_report("logger_add_destination()", add_status == 0, "a destination that logs");
  failure_count += unit_test_report("a destination that logs", call_count == 2, "it gets the two messages of the program, and none of its own");
  failure_count += unit_test_report("a destination that logs", lost_count == 2, "its own two errors count as lost, and what nobody wants doesn't");
  return failure_count;
}

/**
 * A destination that wants to change the list of destinations.
 */
struct list_changer {

  /**
   * Itself, which it wants to remove.
   *
   * @var struct logger_destination self.
   */
  struct logger_destination self;

  /**
   * Another one, which it wants to add.
   *
   * @var struct logger_destination other.
   */
  struct logger_destination other;

  /**
   * What logger_remove_destination() gave.
   *
   * @var int remove_status.
   */
  int remove_status;

  /**
   * What logger_add_destination() gave.
   *
   * @var int add_status.
   */
  int add_status;
};

/**
 * Take a message, and try to change the list.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The struct list_changer.
 *
 * @return int
 *   0.
 */
static int change_list(const struct logger_message *message, void *context) {
  struct list_changer *changer = context;
  (void)message;
  changer->remove_status = logger_remove_destination(&changer->self);
  changer->add_status = logger_add_destination(&changer->other);
  return 0;
}

/**
 * Let a destination remove itself and add another one. If it could, the next one
 * would miss the message, and nothing would count it.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_changing_destination(void) {
  struct recorder next = {.answer = 0};
  struct recorder late = {.answer = 0};
  struct list_changer changer = {
    .self = {change_list, &changer, LOGGER_DEBUG},
    .other = {record_message, &late, LOGGER_DEBUG},
    .remove_status = 0,
    .add_status = 0,
  };
  struct logger_destination working = {record_message, &next, LOGGER_DEBUG};
  int add_status = logger_add_destination(&changer.self);
  add_status += logger_add_destination(&working);
  logger_log(LOGGER_INFO, "tests", "a text");
  int failure_count = unit_test_report("logger_add_destination()", add_status == 0, "a destination that changes the list, and one behind it");
  failure_count += unit_test_report("a destination that changes the list", changer.remove_status == 1, "it can't remove itself");
  failure_count += unit_test_report("a destination that changes the list", changer.add_status == 1, "it can't add another one");
  failure_count += unit_test_report("a destination that changes the list", next.message_count == 1, "the one behind it gets the message");
  failure_count += unit_test_report("a destination that changes the list", late.message_count == 0, "the other one doesn't");
  failure_count += check_add(&changer.other, 0, "the program can add it after the message");
  failure_count += check_remove(&changer.self, 0, "the program can remove it after the message");
  logger_remove_destination(&changer.other);
  logger_remove_destination(&working);
  return failure_count;
}

/** {@inheritdoc} */
int run_destination_unit_tests(void) {
  int failure_count = test_refused();
  failure_count += test_many();
  failure_count += test_failing();
  failure_count += test_logging_destination();
  failure_count += test_changing_destination();
  if (failure_count > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
