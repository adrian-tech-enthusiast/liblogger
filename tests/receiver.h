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
 * @file receiver.h
 * @brief A destination that keeps its last message, and loses it when a test asks
 *   for that.
 */

#ifndef RECEIVER_H
#define RECEIVER_H

#include <stdbool.h>
#include "../include/logger.h"

/**
 * What a destination of the tests got.
 */
struct receiver {

  /**
   * How many messages came.
   *
   * @var int message_count.
   */
  int message_count;

  /**
   * The last one. Its text is a copy in the field below.
   *
   * @var struct logger_message last.
   */
  struct logger_message last;

  /**
   * The text of the last one.
   *
   * @var char text[LOGGER_LINE_SIZE + 1].
   */
  char text[LOGGER_LINE_SIZE + 1];

  /**
   * What the destination answers: true, or false for a message that is lost.
   *
   * @var bool answer.
   */
  bool answer;
};

/**
 * Give the destination that hands its messages to a receiver. It changes errno, as a
 * failed call of the system does.
 *
 * @param struct receiver *receiver
 *   The receiver.
 * @param enum logger_level lowest_level
 *   The least important level that it takes.
 *
 * @return struct logger_destination
 *   The destination.
 */
struct logger_destination receiver_destination(struct receiver *receiver, enum logger_level lowest_level);

#endif // RECEIVER_H
