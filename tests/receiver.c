/**
 * @file receiver.c
 * @brief A destination that keeps its last message, and loses it when a test asks
 *   for that.
 */

#include <errno.h>
#include <stdio.h>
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
