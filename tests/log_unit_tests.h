#ifndef LOG_UNIT_TESTS_H
#define LOG_UNIT_TESTS_H

/**
 * Test what logger_log() sends, and what it counts as lost.
 *
 * @return int
 *   EXIT_SUCCESS when every test passes; otherwise EXIT_FAILURE.
 */
int run_log_unit_tests(void);

#endif // LOG_UNIT_TESTS_H
