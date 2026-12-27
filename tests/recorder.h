/**
 * @file recorder.h
 * @brief A destination that fails when a test asks for it, and knows who was first.
 */
#ifndef RECORDER_H
#define RECORDER_H

#include "../include/logger.h"

/**
 * What a destination of the tests got.
 */
struct recorder {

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
   * @var char text[100].
   */
  char text[100];

  /**
   * What the destination answers: 0, or 1 for a message that is lost.
   *
   * @var int answer.
   */
  int answer;

  /**
   * The number of messages that all recorders had got when the last one came
   * here, this one included. It says who was first.
   *
   * @var int turn.
   */
  int turn;
};

/**
 * Write a message down: the function of a destination, whose context is a
 * recorder.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param void *context
 *   The recorder.
 *
 * @return int
 *   The recorder's answer.
 */
int record_message(const struct logger_message *message, void *context);

#endif // RECORDER_H
