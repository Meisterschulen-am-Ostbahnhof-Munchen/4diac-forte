/*******************************************************************************
 * Copyright (c) 2011, 2018 ACIN, fortiss GmbH,
 *               2018 Johannes Kepler University, HR Agrartechnik GmbH
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * http://www.eclipse.org/legal/epl-2.0.
 *
 * SPDX-License-Identifier: EPL-2.0
 *
 * Contributors:
 *   Ingo Hegny - initial API and implementation and/or initial documentation
 *   Jose Cabral - Add dummy function for throw_exception
 *   Alois Zoitl - migrated fb tests to boost test infrastructure
 *   Franz Hoepfinger - run the tests in a FreeRTOS task with the FreeRTOS architecture
 *******************************************************************************/
#define BOOST_TEST_MODULE FORTE_TESTS
#ifdef FORTE_TESTS_FREERTOS
// the tests run inside a FreeRTOS task, main() below starts the scheduler
#define BOOST_TEST_NO_MAIN
#endif
#include <boost/test/included/unit_test.hpp>
#include "core/fbtests/fbtesterglobalfixture.h"

#if defined(BOOST_NO_EXCEPTIONS) &&                                                                                    \
    BOOST_VERSION < 106500 // At least Boost v1.65 provides a simple NO_EXCEPTION version of throw_exception
void boost::throw_exception(std::exception const &) {
  // dummy
}
#endif

namespace forte::test {
  BOOST_TEST_GLOBAL_FIXTURE(CFBTestDataGlobalFixture);
} // namespace forte::test

#ifdef FORTE_TESTS_FREERTOS
#include <cstdlib>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {
  int gArgc;
  char **gArgv;
  int gResult = EXIT_FAILURE;

  void testTask(void *) {
    gResult = boost::unit_test::unit_test_main(&init_unit_test_suite, gArgc, gArgv);
    vTaskEndScheduler();
  }
} // namespace

int main(int argc, char *argv[]) {
  gArgc = argc;
  gArgv = argv;
  constexpr configSTACK_DEPTH_TYPE testStackDepth = 1024 * 1024 / sizeof(StackType_t);
  // below forte's threads (CFreeRTOSThread), so a thread the tests wake runs at once
  constexpr UBaseType_t testPriority = tskIDLE_PRIORITY + 1;
  if (xTaskCreate(testTask, "forte_test", testStackDepth, nullptr, testPriority, nullptr) != pdPASS) {
    return EXIT_FAILURE;
  }
  vTaskStartScheduler();
  return gResult;
}
#endif
