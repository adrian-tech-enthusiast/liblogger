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
 * @file destination_unit_tests.c
 * @brief The tests of the list of destinations, and of destinations that fail, log or
 *   change the list.
 */

#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/logger.h"
#include "destination_unit_tests.h"
#include "logger_checks.h"
#include "receiver.h"

/**
 * One destination more than the logger takes.
 */
#define DESTINATION_COUNT (LOGGER_DESTINATION_LIMIT + 1)

/**
 * The letters of the destinations that got the last message, in their order.
 */
static char received_by[2 * DESTINATION_COUNT] = "";

/**
 * Take a message, and write a letter down for it.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The letter of the destination.
 *
 * @return int
 *   0, or 1 when there is no room for the letter.
 */
static int write_letter(const struct logger_message *message, void *context) {
  (void)message;
  const char *letter = context;
  size_t length = strlen(received_by);
  if (length + 1 == sizeof(received_by)) {
    return 1;
  }
  received_by[length] = *letter;
  received_by[length + 1] = '\0';
  return 0;
}

/**
 * Log one message, and check which destinations get it, and in which order.
 *
 * @param const char *expected
 *   Their letters.
 * @param const char *name
 *   What is checked.
 *
 * @return int
 *   0 when it is right; otherwise 1.
 */
static int check_receivers(const char *expected, const char *name) {
  received_by[0] = '\0';
  logger_log(LOGGER_ERROR, "tests", "a text");
  return unit_test_text(name, received_by, expected);
}

/**
 * Add the destinations that are refused: each one lacks one thing.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_refused(void) {
  struct receiver receiver = {.answer = 0};
  struct logger_destination without_function = {NULL, &receiver, LOGGER_DEBUG};
  struct logger_destination below = receiver_destination(&receiver, (enum logger_level)-1);
  struct logger_destination above = receiver_destination(&receiver, (enum logger_level)8);
  int failure_count = check_add(NULL, 1, "NULL is refused");
  failure_count += check_add(&without_function, 1, "a destination without a function is refused");
  failure_count += check_add(&below, 1, "a level below the first one is refused");
  failure_count += check_add(&above, 1, "a level above the last one is refused");
  failure_count += check_remove(&without_function, 1, "one that was refused isn't there");
  failure_count += check_remove(NULL, 1, "NULL isn't there");
  return failure_count;
}

/**
 * Fill the list, from its first place to its last one.
 *
 * @param const struct logger_destination *destinations
 *   The destinations a to i. None is in the list.
 *
 * @return int
 *   The number of tests that failed.
 */
static int check_full_list(const struct logger_destination *destinations) {
  int refused_count = 0;
  for (int i = 0; i < LOGGER_DESTINATION_LIMIT - 1; i++) {
    refused_count += logger_add_destination(&destinations[i]);
  }
  int failure_count = unit_test_report("logger_add_destination()", refused_count == 0, "seven new ones are added");
  failure_count += check_add(&destinations[2], 1, "one that is there already is refused");
  failure_count += check_add(&destinations[7], 0, "the eighth one is added");
  failure_count += check_add(&destinations[8], 1, "a ninth one is refused");
  return failure_count + check_receivers("abcdefgh", "all eight, in the order in which they were added");
}

/**
 * Take the first one, one in the middle and the last one out of the full list, and
 * add the ninth.
 *
 * @param const struct logger_destination *destinations
 *   The destinations a to i. All but i are in the list.
 *
 * @return int
 *   The number of tests that failed.
 */
static int check_gaps(const struct logger_destination *destinations) {
  int failure_count = check_remove(&destinations[0], 0, "the first one is removed");
  failure_count += check_remove(&destinations[3], 0, "one in the middle is removed");
  failure_count += check_remove(&destinations[7], 0, "the last one is removed");
  failure_count += check_remove(&destinations[3], 1, "one that was removed isn't there");
  failure_count += check_receivers("bcefg", "the five that are left, in their order");
  failure_count += check_add(&destinations[8], 0, "there is room for a new one");
  return failure_count + check_receivers("bcefgi", "the new one is the last");
}

/**
 * Empty the list.
 *
 * @param const struct logger_destination *destinations
 *   The destinations a to i. b, c, e, f, g and i are in the list.
 *
 * @return int
 *   The number of tests that failed.
 */
static int check_empty_list(const struct logger_destination *destinations) {
  static const size_t places[] = {1, 2, 4, 5, 6, 8};
  int refused_count = 0;
  for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
    refused_count += logger_remove_destination(&destinations[places[i]]);
  }
  int failure_count = unit_test_report("logger_remove_destination()", refused_count == 0, "the six that are left are removed");
  return failure_count + check_receivers("", "nobody, after all were removed");
}

/**
 * Fill the list with destinations, take some out, and then all.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_many(void) {
  char letters[] = "abcdefghi";
  struct logger_destination destinations[DESTINATION_COUNT];
  for (int i = 0; i < DESTINATION_COUNT; i++) {
    struct logger_destination destination = {write_letter, &letters[i], LOGGER_DEBUG};
    destinations[i] = destination;
  }
  int failure_count = check_full_list(destinations);
  failure_count += check_gaps(destinations);
  return failure_count + check_empty_list(destinations);
}

/**
 * Let two of three destinations fail. The second one takes only errors.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_failing(void) {
  struct receiver receivers[] = {{.answer = 1}, {.answer = 1}, {.answer = 0}};
  struct logger_destination failing = receiver_destination(&receivers[0], LOGGER_DEBUG);
  struct logger_destination silent = receiver_destination(&receivers[1], LOGGER_ERROR);
  struct logger_destination working = receiver_destination(&receivers[2], LOGGER_DEBUG);
  int failure_count = check_add(&failing, 0, "one that fails");
  failure_count += check_add(&silent, 0, "one that fails, and takes only errors");
  failure_count += check_add(&working, 0, "one that works");
  size_t lost_once = count_lost(LOGGER_WARNING);
  size_t lost_twice = count_lost(LOGGER_ERROR);
  failure_count += unit_test_report("a destination that fails", lost_once == 1, "a message that one of them loses counts once");
  failure_count += unit_test_report("a destination that fails", lost_twice == 2, "a message that two of them lose counts twice");
  failure_count += unit_test_report("a destination that fails", receivers[2].message_count == 2, "one that comes later still gets every message");
  failure_count += check_remove(&failing, 0, "the one that fails");
  failure_count += check_remove(&silent, 0, "the one for errors");
  return failure_count + check_remove(&working, 0, "the one that works");
}

/**
 * An answer of a destination, and whether its message counts as lost.
 */
struct answer_case {

  /**
   * The answer.
   *
   * @var int answer.
   */
  int answer;

  /**
   * How many messages are lost.
   *
   * @var size_t lost_count.
   */
  size_t lost_count;

  /**
   * What the case is.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The answers: every one but 0 says that the message is lost, as the status of a system
 * call does with -1.
 */
static const struct answer_case answer_cases[] = {
  {0, 0, "with the answer 0, nothing is lost"},
  {1, 1, "with the answer 1, the message is lost"},
  {-1, 1, "with the answer -1, the message is lost"},
};

/**
 * Let a destination give each of the answers.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_answers(void) {
  struct receiver receiver = {.answer = 0};
  struct logger_destination destination = receiver_destination(&receiver, LOGGER_DEBUG);
  int failure_count = check_add(&destination, 0, "the one that answers");
  for (size_t i = 0; i < sizeof(answer_cases) / sizeof(answer_cases[0]); i++) {
    receiver.answer = answer_cases[i].answer;
    size_t lost_count = count_lost(LOGGER_WARNING);
    failure_count += unit_test_report("logger_lost_count()", lost_count == answer_cases[i].lost_count, answer_cases[i].name);
  }
  return failure_count + check_remove(&destination, 0, "the one that answers");
}

/**
 * Take a message, and log three more: one that would come back here, and two that nobody
 * wants, one with each function.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The number of calls, an int.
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
  logger_log_formatted(LOGGER_DEBUG, "tests", "a second one", 12);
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
  struct receiver receiver = {.answer = 0};
  struct logger_destination logging = {log_again, &call_count, LOGGER_WARNING};
  struct logger_destination second = receiver_destination(&receiver, LOGGER_WARNING);
  int failure_count = check_add(&logging, 0, "a destination that logs");
  failure_count += check_add(&second, 0, "a second one behind it");
  size_t lost_count = count_lost(LOGGER_WARNING);
  lost_count += count_lost(LOGGER_WARNING);
  failure_count += unit_test_report("a destination that logs", call_count == 2 && receiver.message_count == 2, "both get the two messages of the program, and none of its own");
  failure_count += unit_test_report("a destination that logs", lost_count == 2, "each of its own two errors counts once, and what nobody wants doesn't");
  failure_count += check_remove(&logging, 0, "the destination that logs");
  return failure_count + check_remove(&second, 0, "the second one behind it");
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
 * Log a message while a changer and a receiver behind it are in the list.
 *
 * @param const struct list_changer *changer
 *   The changer.
 * @param const struct receiver *next
 *   The receiver behind it.
 * @param const struct receiver *late
 *   The receiver that the changer wants to add.
 *
 * @return int
 *   The number of tests that failed.
 */
static int check_unchanged_list(const struct list_changer *changer, const struct receiver *next, const struct receiver *late) {
  logger_log(LOGGER_INFO, "tests", "a text");
  int failure_count = unit_test_report("a destination that changes the list", changer->remove_status == 1, "it can't remove itself");
  failure_count += unit_test_report("a destination that changes the list", changer->add_status == 1, "it can't add another one");
  failure_count += unit_test_report("a destination that changes the list", next->message_count == 1, "the one behind it gets the message");
  return failure_count + unit_test_report("a destination that changes the list", late->message_count == 0, "the other one doesn't");
}

/**
 * Let a destination remove itself and add another one. If it could, the next one
 * would miss the message, and nothing would count it.
 *
 * @return int
 *   The number of tests that failed.
 */
static int test_changing_destination(void) {
  struct receiver next = {.answer = 0};
  struct receiver late = {.answer = 0};
  struct list_changer changer = {.remove_status = 0, .add_status = 0};
  struct logger_destination self = {change_list, &changer, LOGGER_DEBUG};
  changer.self = self;
  changer.other = receiver_destination(&late, LOGGER_DEBUG);
  struct logger_destination working = receiver_destination(&next, LOGGER_DEBUG);
  int failure_count = check_add(&changer.self, 0, "a destination that changes the list");
  failure_count += check_add(&working, 0, "one behind it");
  failure_count += check_unchanged_list(&changer, &next, &late);
  failure_count += check_add(&changer.other, 0, "the program can add it after the message");
  failure_count += check_remove(&changer.self, 0, "the program can remove it after the message");
  failure_count += check_remove(&changer.other, 0, "the one that was added late");
  return failure_count + check_remove(&working, 0, "the one behind it");
}

/** {@inheritdoc} */
int run_destination_unit_tests(void) {
  int failure_count = test_refused();
  failure_count += test_many();
  failure_count += test_failing();
  failure_count += test_answers();
  failure_count += test_logging_destination();
  failure_count += test_changing_destination();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
