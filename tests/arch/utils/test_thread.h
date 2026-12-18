/*******************************************************************************
 * Copyright (c) 2026 HR Agrartechnik GmbH
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * http://www.eclipse.org/legal/epl-2.0.
 *
 * SPDX-License-Identifier: EPL-2.0
 *
 * Contributors:
 *    Franz Hoepfinger - initial implementation
 *******************************************************************************/

#pragma once

#include <functional>
#include <utility>

#include "forte/arch/forte_thread.h"

namespace forte::test {
  //! Runs a function in a forte thread and joins it when destroyed, like std::jthread. Unlike a std::thread it is a
  //! FreeRTOS task with the FreeRTOS architecture, so the function may use forte's threads, semaphores and locks.
  class CTestThread final : public arch::CThread {
    public:
      explicit CTestThread(std::function<void()> paFunction) : mFunction(std::move(paFunction)) {
        start();
      }

      ~CTestThread() override {
        end();
      }

    private:
      void run() override {
        mFunction();
      }

      std::function<void()> mFunction;
  };
} // namespace forte::test
