/**
 * @file stream_unit_tests.h
 * @brief The tests of a stream.
 */

#ifndef STREAM_UNIT_TESTS_H
#define STREAM_UNIT_TESTS_H

/**
 * Test a stream that can't be used, one that changes, and a disk that is full.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_stream_unit_tests(void);

#endif // STREAM_UNIT_TESTS_H
