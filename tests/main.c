/**
 * @file main.c
 * @brief Runs every group of tests.
 */

#include <stdlib.h>
#include "destination_unit_tests.h"
#include "log_unit_tests.h"
#include "recorder_unit_tests.h"
#include "stream_unit_tests.h"
#include "thread_unit_tests.h"

/**
 * Run every unit test.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  int log_status = run_log_unit_tests();
  int destination_status = run_destination_unit_tests();
  int stream_status = run_stream_unit_tests();
  int thread_status = run_thread_unit_tests();
  int recorder_status = run_recorder_unit_tests();
  if (log_status == EXIT_FAILURE || destination_status == EXIT_FAILURE || recorder_status == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (stream_status == EXIT_FAILURE || thread_status == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
