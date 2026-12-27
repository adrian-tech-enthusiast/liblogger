/**
 * @file receiver.c
 * @brief A destination that keeps its last message, and loses it when a test asks
 *   for that; and the checks that several groups of tests share.
 */

#include <errno.h>
#include <stdio.h>
#include <test.h>
#include "receiver.h"

/**
 * Keep a message: the function of the destination.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param void *context
 *   The receiver.
 *
 * @return int
 *   The receiver's answer.
 */
static int receive_message(const struct logger_message *message, void *context) {
  struct receiver *receiver = context;
  receiver->message_count++;
  receiver->last = *message;

  // Every text of the tests is shorter than 100 bytes.
  (void)snprintf(receiver->text, sizeof(receiver->text), "%s", message->text);
  errno = ENOSPC;
  return receiver->answer;
}

/** {@inheritdoc} */
struct logger_destination receiver_destination(struct receiver *receiver, enum logger_level lowest_level) {
  struct logger_destination destination = {.write_message = receive_message, .context = receiver, .lowest_level = lowest_level};
  return destination;
}

/** {@inheritdoc} */
int check_add(const struct logger_destination *destination, int expected_status, const char *name) {
  int status = logger_add_destination(destination);
  return unit_test_report("logger_add_destination()", status == expected_status, name);
}

/** {@inheritdoc} */
int check_remove(const struct logger_destination *destination, int expected_status, const char *name) {
  int status = logger_remove_destination(destination);
  return unit_test_report("logger_remove_destination()", status == expected_status, name);
}

/** {@inheritdoc} */
size_t count_lost(enum logger_level level) {
  size_t lost_before = logger_lost_count();
  logger_log(level, "tests", "a text");
  return logger_lost_count() - lost_before;
}
