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
 * @file receiver.c
 * @brief A destination that keeps its last message, and loses it when a test asks
 *   for that.
 */

#include <errno.h>
#include <stdbool.h>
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
 * @return bool
 *   The receiver's answer.
 */
static bool receive_message(const struct logger_message *message, void *context) {
  struct receiver *receiver = context;
  receiver->message_count++;
  receiver->last = *message;

  // Every text of the tests is as long as a line at most, and a longer one would show.
  (void)snprintf(receiver->text, sizeof(receiver->text), "%s", message->text);
  errno = ENOSPC;
  return receiver->answer;
}

/** {@inheritdoc} */
struct logger_destination receiver_destination(struct receiver *receiver, enum logger_level lowest_level) {
  struct logger_destination destination = {.write_message = receive_message, .context = receiver, .lowest_level = lowest_level};
  return destination;
}
