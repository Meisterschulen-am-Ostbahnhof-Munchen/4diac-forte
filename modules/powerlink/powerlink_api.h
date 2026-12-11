/*******************************************************************************
 * Copyright (c) 2026 HR Agrartechnik GmbH
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * http://www.eclipse.org/legal/epl-2.0.
 *
 * SPDX-License-Identifier: EPL-2.0
 *
 * Contributors:
 *   Franz Höpfinger - initial API and implementation and/or initial documentation
 *******************************************************************************/
#ifndef POWERLINK_API_H
#define POWERLINK_API_H

/*! \file
 * \brief C interface between the POWERLINK function blocks and the openPOWERLINK MN stack
 *
 * The function blocks use only this interface, so the stack can live in a different binary than the
 * function blocks, e.g., in the firmware of an embedded device that loads the function blocks at run time.
 * Therefore the interface uses C types only.
 *
 * The process image is seen from the application:
 * - TO_NET: outputs to the controlled nodes (openPOWERLINK: process image "In")
 * - FROM_NET: inputs from the controlled nodes (openPOWERLINK: process image "Out", xap.xml: type="output")
 *
 * The layout of the process image (xap.xml) is the business of the caller, the stack only gets the sizes.
 */

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  PLK_API_OK = 0,
  PLK_API_NOT_AVAILABLE, //!< no POWERLINK stack in this build or on this device
  PLK_API_BUSY, //!< the stack is already running
  PLK_API_INVALID_ARG,
  PLK_API_NOT_OPERATIONAL, //!< the stack is not running or has no process image
  PLK_API_ERROR
} plk_api_result_t;

typedef enum { PLK_API_DIR_TO_NET, PLK_API_DIR_FROM_NET } plk_api_dir_t;

/*! \brief Start the managing node
 *
 * \param cdcFile       concise device configuration created by openCONFIGURATOR (mnobd.cdc)
 * \param ifName        network interface: name, MAC address or part of the description; may be ignored by
 *                      devices with only one POWERLINK interface
 * \param piSizeToNet   size of the TO_NET process image in bytes
 * \param piSizeFromNet size of the FROM_NET process image in bytes
 */
plk_api_result_t plk_api_start(const char *cdcFile, const char *ifName, uint32_t piSizeToNet, uint32_t piSizeFromNet);

//! Stop the managing node; the cycle listeners are removed
plk_api_result_t plk_api_stop(void);

/*! \brief State of the managing node
 *
 * \param nmtState    NMT state of the managing node (tNmtState of openPOWERLINK, low byte), may be NULL
 * \param operational true once a controlled node has become operational, may be NULL
 */
plk_api_result_t plk_api_get_state(uint8_t *nmtState, bool *operational);

/*! \brief Copy from the FROM_NET process image, consistent with respect to one cycle
 *
 * \param piOffset offset in the process image in bytes
 */
plk_api_result_t plk_api_read(uint32_t piOffset, void *dst, uint16_t size);

/*! \brief Copy into the TO_NET process image, consistent with respect to one cycle
 *
 * \param piOffset offset in the process image in bytes
 */
plk_api_result_t plk_api_write(uint32_t piOffset, const void *src, uint16_t size);

/*! \brief Write single bits of the TO_NET process image, e.g., digital outputs
 *
 * For every byte: image = (image & ~mask) | (src & mask). Bits of channels that share a byte with other
 * channels are written without a read-modify-write cycle of the caller.
 */
plk_api_result_t plk_api_write_masked(uint32_t piOffset, const void *src, const void *mask, uint16_t size);

/*! \brief Call cb once per POWERLINK cycle after the FROM_NET process image has been updated
 *
 * The callback runs in a task of the stack, not in an interrupt. It may call plk_api_read, plk_api_write and
 * plk_api_write_masked, but must neither add or remove cycle listeners nor stop the stack.
 * \return listener id >= 0, or -1 if no more listeners can be registered
 */
int plk_api_add_cycle_listener(void (*cb)(void *param), void *param);

void plk_api_remove_cycle_listener(int id);

#ifdef __cplusplus
}
#endif

#endif // POWERLINK_API_H
