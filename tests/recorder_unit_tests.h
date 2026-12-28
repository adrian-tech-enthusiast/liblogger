/**
 * @file recorder_unit_tests.h
 * @brief The tests of the recorder that keeps messages for a test.
 */

#ifndef RECORDER_UNIT_TESTS_H
#define RECORDER_UNIT_TESTS_H

/**
 * Test what a recorder keeps, and that it never looks silent when it isn't.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_recorder_unit_tests(void);

#endif // RECORDER_UNIT_TESTS_H
