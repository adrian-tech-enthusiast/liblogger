/**
 * @file recorder.c
 * @brief A destination that fails when a test asks for it, and changes errno.
 */

#include <errno.h>
#include <stdio.h>
#include "recorder.h"

/** {@inheritdoc} */
int record_message(const struct logger_message *message, void *context) {
  static int turn_count = 0;
  struct recorder *recorder = context;
  turn_count++;
  recorder->message_count++;
  recorder->turn = turn_count;
  recorder->last = *message;

  // Every text of the tests is shorter than 100 bytes.
  (void)snprintf(recorder->text, sizeof(recorder->text), "%s", message->text);

  // As a failed call of the system does.
  errno = ENOSPC;
  return recorder->answer;
}
