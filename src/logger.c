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
 * Look at a call. A wrong one counts as a lost message, whether anybody listens or not.
 *
 * @param enum logger_level level
 *   How important the message is.
 * @param const char *source
 *   Which part of the program speaks.
 * @param const char *text
 *   The text. Nobody reads it here.
 *
 * @return int
 *   0 when it is right; 1 when it has an unknown level, no source or no text.
 */
static int check_call(enum logger_level level, const char *source, const char *text) {
  if (!logger_internal_is_level(level) || source == NULL || text == NULL) {
    logger_internal_count_lost_message();
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
void logger_log(enum logger_level level, const char *source, const char *text) {
  int call_status = check_call(level, source, text);
  if (call_status != 0 || !logger_is_on(level)) {
    return;
  }
  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = 0};
  logger_internal_deliver_message(&message);
}

/** {@inheritdoc} */
void logger_log_formatted(enum logger_level level, const char *source, const char *text, int length) {
  int call_status = check_call(level, source, text);
  if (call_status != 0 || !logger_is_on(level)) {
    return;
  }

  // After a failed snprintf() the text may have no end.
  if (length < 0) {
    logger_log(level, source, "(this message could not be written)");
    return;
  }
  size_t text_length = strlen(text);
  int is_cut_off = (text_length < (size_t)length);
  struct logger_message message = {.level = level, .source = source, .text = text, .is_cut_off = is_cut_off};
  logger_internal_deliver_message(&message);
}
