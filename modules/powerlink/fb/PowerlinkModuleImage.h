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
#ifndef POWERLINKMODULEIMAGE_H
#define POWERLINKMODULEIMAGE_H

#include "ProcessImageConfig.h"
#include "powerlink_api.h"

#include <cstdint>
#include <vector>

namespace forte::powerlink {

/*! \brief Process image of one module of a controlled node
 *
 * Holds a copy of the bytes the channels of the module occupy, so all channels of the module are read
 * or written with one call of the C interface, consistent with respect to one POWERLINK cycle.
 * 16 bit channels are little endian, as POWERLINK transfers them.
 */
class CPowerlinkModuleImage {
  public:
    /*! \brief Look up the channels of the module
     *
     * \param paFirstChannel number of channels to skip, e.g., the status channel of an input module
     * \return false if the module has no channels in the given direction
     */
    bool init(plk_api_dir_t paDir, unsigned int paCnId, unsigned int paModId, unsigned int paFirstChannel);

    size_t getNumChannels() const {
      return mChannels.size();
    }

    //! Copy the module's part of the FROM_NET process image
    plk_api_result_t read();

    //! Write the channels set since the last write to the TO_NET process image
    plk_api_result_t write();

    bool getBit(size_t paChannel) const;
    int16_t getInt16(size_t paChannel) const;

    void setBit(size_t paChannel, bool paValue);
    void setInt16(size_t paChannel, int16_t paValue);

  private:
    std::vector<SPowerlinkChannel> mChannels;
    uint32_t mOffset{0};
    std::vector<uint8_t> mData;
    std::vector<uint8_t> mMask;
};

} // namespace forte::powerlink

#endif // POWERLINKMODULEIMAGE_H
