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

#include <stdbool.h>
#include <string.h>
#include <test.h>
#include "../include/logger.h"
#include "../include/logger_rule_exceptions.h"
#include "../include/logger_status_codes.h"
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
 * @return bool
 *   true, or false when there is no room for the letter.
 */
static bool write_letter(const struct logger_message *message, void *context) {
  (void)message;
  const char *letter = context;
  size_t length = strlen(received_by);
  if (length + 1 == sizeof(received_by)) {
    return false;
  }
  received_by[length] = *letter;
  received_by[length + 1] = '\0';
  return true;
}

/**
 * Log one message, and check which destinations get it, and in which order.
 *
 * @param const char *expected
 *   Their letters.
 * @param const char *name
 *   What is checked.
 *
 * @return size_t
 *   0 when it is right; otherwise 1.
 */
static size_t check_receivers(const char *expected, const char *name) {
  received_by[0] = '\0';
  logger_log(LOGGER_ERROR, "tests", "a text");
  return unit_test_text(name, received_by, expected);
}

/**
 * Add the destinations that are refused: each one lacks one thing.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_refused(void) {
  struct receiver receiver = {.answer = true};
  struct logger_destination without_function = {NULL, &receiver, LOGGER_DEBUG};
  struct logger_destination below = receiver_destination(&receiver, (enum logger_level)-1);
  struct logger_destination above = receiver_destination(&receiver, (enum logger_level)8);
  size_t failure_count = check_add(NULL, LOGGER_BAD_ARGUMENT, "NULL is refused");
  failure_count += check_add(&without_function, LOGGER_BAD_ARGUMENT, "a destination without a function is refused");
  failure_count += check_add(&below, LOGGER_BAD_ARGUMENT, "a level below the first one is refused");
  failure_count += check_add(&above, LOGGER_BAD_ARGUMENT, "a level above the last one is refused");
  failure_count += check_remove(&without_function, LOGGER_NOT_ADDED, "one that was refused isn't there");
  failure_count += check_remove(NULL, LOGGER_BAD_ARGUMENT, "NULL isn't there");
  return failure_count;
}

/**
 * Fill the list, from its first place to its last one.
 *
 * @param const struct logger_destination *destinations
 *   The destinations a to i. None is in the list.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_full_list(const struct logger_destination *destinations) {
  int refused_count = 0;
  for (int i = 0; i < LOGGER_DESTINATION_LIMIT - 1; i++) {
    enum logger_status status = logger_add_destination(&destinations[i]);
    refused_count += (status == LOGGER_OK) ? 0 : 1;
  }
  size_t failure_count = unit_test_report("logger_add_destination()", "seven new ones are added", refused_count == 0);
  failure_count += check_add(&destinations[2], LOGGER_ADDED_ALREADY, "one that is there already is refused");
  failure_count += check_add(&destinations[7], LOGGER_OK, "the eighth one is added");
  failure_count += check_add(&destinations[8], LOGGER_NO_ROOM, "a ninth one is refused");
  failure_count += check_add(&destinations[3], LOGGER_ADDED_ALREADY, "of a full list, one that is there already isn't a ninth one");
  return failure_count + check_receivers("abcdefgh", "all eight, in the order in which they were added");
}

/**
 * Take the first one, one in the middle and the last one out of the full list, and
 * add the ninth.
 *
 * @param const struct logger_destination *destinations
 *   The destinations a to i. All but i are in the list.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_gaps(const struct logger_destination *destinations) {
  size_t failure_count = check_remove(&destinations[0], LOGGER_OK, "the first one is removed");
  failure_count += check_remove(&destinations[3], LOGGER_OK, "one in the middle is removed");
  failure_count += check_remove(&destinations[7], LOGGER_OK, "the last one is removed");
  failure_count += check_remove(&destinations[3], LOGGER_NOT_ADDED, "one that was removed isn't there");
  failure_count += check_receivers("bcefg", "the five that are left, in their order");
  failure_count += check_add(&destinations[8], LOGGER_OK, "there is room for a new one");
  return failure_count + check_receivers("bcefgi", "the new one is the last");
}

/**
 * Empty the list.
 *
 * @param const struct logger_destination *destinations
 *   The destinations a to i. b, c, e, f, g and i are in the list.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_empty_list(const struct logger_destination *destinations) {
  static const size_t places[] = {1, 2, 4, 5, 6, 8};
  int refused_count = 0;
  for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
    enum logger_status status = logger_remove_destination(&destinations[places[i]]);
    refused_count += (status == LOGGER_OK) ? 0 : 1;
  }
  size_t failure_count = unit_test_report("logger_remove_destination()", "the six that are left are removed", refused_count == 0);
  return failure_count + check_receivers("", "nobody, after all were removed");
}

/**
 * Fill the list with destinations, take some out, and then all.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_many(void) {
  char letters[] = "abcdefghi";
  struct logger_destination destinations[DESTINATION_COUNT];
  for (int i = 0; i < DESTINATION_COUNT; i++) {
    struct logger_destination destination = {write_letter, &letters[i], LOGGER_DEBUG};
    destinations[i] = destination;
  }
  size_t failure_count = check_full_list(destinations);
  failure_count += check_gaps(destinations);
  return failure_count + check_empty_list(destinations);
}

/**
 * Let two of three destinations fail. The second one takes only errors.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_failing(void) {
  struct receiver receivers[] = {{.answer = false}, {.answer = false}, {.answer = true}};
  struct logger_destination failing = receiver_destination(&receivers[0], LOGGER_DEBUG);
  struct logger_destination silent = receiver_destination(&receivers[1], LOGGER_ERROR);
  struct logger_destination working = receiver_destination(&receivers[2], LOGGER_DEBUG);
  size_t failure_count = check_add(&failing, LOGGER_OK, "one that fails");
  failure_count += check_add(&silent, LOGGER_OK, "one that fails, and takes only errors");
  failure_count += check_add(&working, LOGGER_OK, "one that works");
  size_t lost_once = count_lost(LOGGER_WARNING);
  size_t lost_twice = count_lost(LOGGER_ERROR);
  failure_count += unit_test_report("a destination that fails", "a message that one of them loses counts once", lost_once == 1);
  failure_count += unit_test_report("a destination that fails", "a message that two of them lose counts twice", lost_twice == 2);
  failure_count += unit_test_report("a destination that fails", "one that comes later still gets every message", receivers[2].message_count == 2);
  failure_count += check_remove(&failing, LOGGER_OK, "the one that fails");
  failure_count += check_remove(&silent, LOGGER_OK, "the one for errors");
  return failure_count + check_remove(&working, LOGGER_OK, "the one that works");
}

/**
 * An answer of a destination, and whether its message counts as lost.
 */
struct answer_case {

  /**
   * The answer.
   *
   * @var bool answer.
   */
  bool answer;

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
 * The answers.
 */
static const struct answer_case answer_cases[] = {
  {true, 0, "with the answer true, nothing is lost"},
  {false, 1, "with the answer false, the message is lost"},
};

/**
 * Let a destination give each of the answers.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_answers(void) {
  struct receiver receiver = {.answer = true};
  struct logger_destination destination = receiver_destination(&receiver, LOGGER_DEBUG);
  size_t failure_count = check_add(&destination, LOGGER_OK, "the one that answers");
  for (size_t i = 0; i < sizeof(answer_cases) / sizeof(answer_cases[0]); i++) {
    receiver.answer = answer_cases[i].answer;
    size_t lost_count = count_lost(LOGGER_WARNING);
    failure_count += unit_test_report("logger_lost_count()", answer_cases[i].name, lost_count == answer_cases[i].lost_count);
  }
  return failure_count + check_remove(&destination, LOGGER_OK, "the one that answers");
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
 * @return bool
 *   true.
 */
static bool log_again(const struct logger_message *message, void *context) {
  int *call_count = context;
  (void)message;
  (*call_count)++;
  logger_log(LOGGER_ERROR, "tests", "a message about a message");
  logger_log(LOGGER_DEBUG, "tests", "a message for nobody");
  logger_log_text(LOGGER_DEBUG, "tests", "message %d for nobody", 2);
  return true;
}

/**
 * Let a destination log. Without a guard it would call itself until the stack is
 * full.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_logging_destination(void) {
  int call_count = 0;
  struct receiver receiver = {.answer = true};
  struct logger_destination logging = {log_again, &call_count, LOGGER_WARNING};
  struct logger_destination second = receiver_destination(&receiver, LOGGER_WARNING);
  size_t failure_count = check_add(&logging, LOGGER_OK, "a destination that logs");
  failure_count += check_add(&second, LOGGER_OK, "a second one behind it");
  size_t lost_count = count_lost(LOGGER_WARNING);
  lost_count += count_lost(LOGGER_WARNING);
  failure_count += unit_test_report("a destination that logs", "both get the two messages of the program, and none of its own", call_count == 2 && receiver.message_count == 2);
  failure_count += unit_test_report("a destination that logs", "each of its own two errors counts once, and what nobody wants doesn't", lost_count == 2);
  failure_count += check_remove(&logging, LOGGER_OK, "the destination that logs");
  return failure_count + check_remove(&second, LOGGER_OK, "the second one behind it");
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
   * @var enum logger_status remove_status.
   */
  enum logger_status remove_status;

  /**
   * What logger_add_destination() gave.
   *
   * @var enum logger_status add_status.
   */
  enum logger_status add_status;

  /**
   * What logger_remove_destination() gave for NULL.
   *
   * @var enum logger_status empty_remove_status.
   */
  enum logger_status empty_remove_status;

  /**
   * What logger_add_destination() gave for NULL.
   *
   * @var enum logger_status empty_add_status.
   */
  enum logger_status empty_add_status;
};

/**
 * Take a message, and try to change the list.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   The struct list_changer.
 *
 * @return bool
 *   true.
 */
static bool change_list(const struct logger_message *message, void *context) {
  struct list_changer *changer = context;
  (void)message;
  changer->remove_status = logger_remove_destination(&changer->self);
  changer->add_status = logger_add_destination(&changer->other);
  changer->empty_remove_status = logger_remove_destination(NULL);
  changer->empty_add_status = logger_add_destination(NULL);
  return true;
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
 * @return size_t
 *   The number of tests that failed.
 */
static size_t check_unchanged_list(const struct list_changer *changer, const struct receiver *next, const struct receiver *late) {
  logger_log(LOGGER_INFO, "tests", "a text");
  size_t failure_count = unit_test_report("a destination that changes the list", "it can't remove itself", changer->remove_status == LOGGER_INSIDE_A_MESSAGE);
  failure_count += unit_test_report("a destination that changes the list", "it can't add another one", changer->add_status == LOGGER_INSIDE_A_MESSAGE);
  failure_count += unit_test_report("a destination that changes the list", "removing NULL has the same answer", changer->empty_remove_status == LOGGER_INSIDE_A_MESSAGE);
  failure_count += unit_test_report("a destination that changes the list", "adding NULL has the same answer", changer->empty_add_status == LOGGER_INSIDE_A_MESSAGE);
  failure_count += unit_test_report("a destination that changes the list", "the one behind it gets the message", next->message_count == 1);
  return failure_count + unit_test_report("a destination that changes the list", "the other one doesn't", late->message_count == 0);
}

/**
 * Let a destination remove itself and add another one. If it could, the next one
 * would miss the message, and nothing would count it.
 *
 * @return size_t
 *   The number of tests that failed.
 */
static size_t test_changing_destination(void) {
  struct receiver next = {.answer = true};
  struct receiver late = {.answer = true};
  struct list_changer changer = {.remove_status = LOGGER_OK, .add_status = LOGGER_OK};
  struct logger_destination self = {change_list, &changer, LOGGER_DEBUG};
  changer.self = self;
  changer.other = receiver_destination(&late, LOGGER_DEBUG);
  struct logger_destination working = receiver_destination(&next, LOGGER_DEBUG);
  size_t failure_count = check_add(&changer.self, LOGGER_OK, "a destination that changes the list");
  failure_count += check_add(&working, LOGGER_OK, "one behind it");
  failure_count += check_unchanged_list(&changer, &next, &late);
  failure_count += check_add(&changer.other, LOGGER_OK, "the program can add it after the message");
  failure_count += check_remove(&changer.self, LOGGER_OK, "the program can remove it after the message");
  failure_count += check_remove(&changer.other, LOGGER_OK, "the one that was added late");
  return failure_count + check_remove(&working, LOGGER_OK, "the one behind it");
}

/** {@inheritdoc} */
size_t run_destination_unit_tests(void) {
  size_t failure_count = test_refused();
  failure_count += test_many();
  failure_count += test_failing();
  failure_count += test_answers();
  failure_count += test_logging_destination();
  failure_count += test_changing_destination();
  return failure_count;
}
