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
#ifndef PROCESSIMAGECONFIG_H
#define PROCESSIMAGECONFIG_H

#include "powerlink_api.h"
#include "ProcessImageMatrix.h"
#include "forte/util/singlet.h"
#include "forte/arch/forte_sync.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace forte::powerlink {

//! One channel of a module in the process image
struct SPowerlinkChannel {
    uint16_t mSizeBits;
    uint32_t mPiOffset;
    uint8_t mBitOffset;
};

/*! \brief Layout of the process image as read from the xap.xml of openCONFIGURATOR
 *
 * Belongs to the function blocks, not to the stack: the stack only gets the sizes of the process image.
 */
// cppcheck-suppress noConstructor
class CProcessImageConfig {
    DECLARE_SINGLETON(CProcessImageConfig)

  public:
    /*! \brief Read the xap.xml and start the stack with the sizes of its process image
     *
     * The layout is only replaced if the stack could be started.
     */
    plk_api_result_t startStack(const char *paXapFile, const char *paCdcFile, const char *paEthDeviceName);

    /*! \brief Channels of a module, the first paFirstChannel channels are skipped
     *
     * \return false if the module has no channels in the given direction
     */
    bool getModuleChannels(plk_api_dir_t paDir,
                           unsigned int paCnId,
                           unsigned int paModId,
                           unsigned int paFirstChannel,
                           std::vector<SPowerlinkChannel> &paChannels);

  private:
    //! application to network (openPOWERLINK process image "In")
    std::unique_ptr<CProcessImageMatrix> mToNet;
    //! network to application (openPOWERLINK process image "Out")
    std::unique_ptr<CProcessImageMatrix> mFromNet;

    arch::CSyncObject mSync;
};

} // namespace forte::powerlink

#endif // PROCESSIMAGECONFIG_H
