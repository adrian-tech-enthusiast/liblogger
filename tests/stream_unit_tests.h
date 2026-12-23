#ifndef STREAM_UNIT_TESTS_H
#define STREAM_UNIT_TESTS_H

/**
 * Test the lines that logger_write_to_stream() writes, and the disk that is full.
 *
 * @return int
 *   EXIT_SUCCESS when every test passes; otherwise EXIT_FAILURE.
 */
int run_stream_unit_tests(void);

#endif // STREAM_UNIT_TESTS_H
