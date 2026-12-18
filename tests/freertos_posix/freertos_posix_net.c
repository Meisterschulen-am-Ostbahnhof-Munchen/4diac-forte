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

#include <lwip/sockets.h>
#include <lwip/tcpip.h>

/* lwIP's tcpip thread is a FreeRTOS task. It is created here, before main() starts the scheduler, and brings up the
 * loopback interface. */
__attribute__((constructor)) static void startLwip(void) {
  tcpip_init(NULL, NULL);
}

/* forte closes sockets with close(), which on the host is the libc function. forte_test is linked with
 * --wrap=close, so lwIP sockets go to lwip_close() and everything else to the real close(). */
int __real_close(int fd);

int __wrap_close(int fd) {
  if (fd >= LWIP_SOCKET_OFFSET && fd < LWIP_SOCKET_OFFSET + MEMP_NUM_NETCONN) {
    return lwip_close(fd);
  }
  return __real_close(fd);
}
