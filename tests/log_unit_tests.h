/**
 * @file log_unit_tests.h
 * @brief The tests of a message on its way.
 */

#ifndef LOG_UNIT_TESTS_H
#define LOG_UNIT_TESTS_H

/**
 * Test what logger_log() sends, and what it counts as lost.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_log_unit_tests(void);

#endif // LOG_UNIT_TESTS_H
