/**
 * @file logger.c
 * @brief The two calls that log a message: they look at what the program gives, and hand it to
 *   logger_delivery.c when somebody listens.
 */

#include <string.h>
#include "../include/logger.h"
#include "logger_delivery.h"
#include "logger_destinations.h"

/**
 * Look at a call, and at who listens. A wrong call counts as a lost message, whether anybody
 * listens or not.
 *
 * @param enum logger_level level
 *   How important the message is.
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text. Nobody reads it here.
 *
 * @return int
 *   1 when its message has to go to somebody. 0 when nobody takes the level, or when the call
 *   has an unknown level, no source or no text.
 */
static int accept_call(enum logger_level level, const char *source, const char *text) {
  if (!logger_internal_is_level(level) || source == NULL || text == NULL) {
    logger_internal_count_lost_message();
    return 0;
  }
  return logger_is_on(level);
}

/** {@inheritdoc} */
void logger_log(enum logger_level level, const char *source, const char *text) {
  if (!accept_call(level, source, text)) {
    return;
  }
  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = 0};
  logger_internal_deliver_message(&message);
}

/** {@inheritdoc} */
void logger_log_formatted(enum logger_level level, const char *source, const char *text, int length) {
  if (!accept_call(level, source, text)) {
    return;
  }
  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = 0};
  if (length < 0) {
    // After a failed snprintf() the text may have no end, so nobody reads it.
    message.text = "(this message could not be written)";
  } else {
    size_t text_length = strlen(text);
    message.is_cut_off = (text_length < (size_t)length);
  }
  logger_internal_deliver_message(&message);
}
