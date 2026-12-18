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

#include <stdio.h>
#include <stdlib.h>

#include <FreeRTOS.h>

void vAssertCalled(const char *const pcFileName, unsigned long ulLine) {
  fprintf(stderr, "FreeRTOS assertion failed: %s:%lu\n", pcFileName, ulLine);
  abort();
}
