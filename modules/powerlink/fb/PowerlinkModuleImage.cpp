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
#include "PowerlinkModuleImage.h"

#include <algorithm>
#include <limits>

namespace forte::powerlink {

bool CPowerlinkModuleImage::init(const plk_api_dir_t paDir,
                                 const unsigned int paCnId,
                                 const unsigned int paModId,
                                 const unsigned int paFirstChannel) {
  mData.clear();
  mMask.clear();
  if (!CProcessImageConfig::getInstance().getModuleChannels(paDir, paCnId, paModId, paFirstChannel, mChannels)) {
    return false;
  }
  if (mChannels.empty()) {
    return true;
  }

  // the bytes occupied by the channels, the layout was checked against the process image size on start up
  uint32_t begin = std::numeric_limits<uint32_t>::max();
  uint32_t end = 0;
  for (const SPowerlinkChannel &channel : mChannels) {
    const uint32_t byteSize = std::max<uint32_t>(1, (channel.mSizeBits + channel.mBitOffset + 7) / 8);
    begin = std::min(begin, channel.mPiOffset);
    end = std::max(end, channel.mPiOffset + byteSize);
  }
  if (end - begin > std::numeric_limits<uint16_t>::max()) {
    mChannels.clear();
    return false;
  }
  mOffset = begin;
  mData.assign(end - begin, 0);
  mMask.assign(end - begin, 0);
  return true;
}

plk_api_result_t CPowerlinkModuleImage::read() {
  if (mData.empty()) {
    return PLK_API_OK;
  }
  return plk_api_read(mOffset, mData.data(), static_cast<uint16_t>(mData.size()));
}

plk_api_result_t CPowerlinkModuleImage::write() {
  if (mData.empty()) {
    return PLK_API_OK;
  }
  return plk_api_write_masked(mOffset, mData.data(), mMask.data(), static_cast<uint16_t>(mData.size()));
}

bool CPowerlinkModuleImage::getBit(const size_t paChannel) const {
  const SPowerlinkChannel &channel = mChannels[paChannel];
  return (mData[channel.mPiOffset - mOffset] & (1U << channel.mBitOffset)) != 0;
}

int16_t CPowerlinkModuleImage::getInt16(const size_t paChannel) const {
  const size_t index = mChannels[paChannel].mPiOffset - mOffset;
  return static_cast<int16_t>(static_cast<uint16_t>(mData[index] | (mData[index + 1] << 8)));
}

void CPowerlinkModuleImage::setBit(const size_t paChannel, const bool paValue) {
  const SPowerlinkChannel &channel = mChannels[paChannel];
  const size_t index = channel.mPiOffset - mOffset;
  const auto bit = static_cast<uint8_t>(1U << channel.mBitOffset);
  mMask[index] |= bit;
  mData[index] = paValue ? static_cast<uint8_t>(mData[index] | bit) : static_cast<uint8_t>(mData[index] & ~bit);
}

void CPowerlinkModuleImage::setInt16(const size_t paChannel, const int16_t paValue) {
  const size_t index = mChannels[paChannel].mPiOffset - mOffset;
  const auto value = static_cast<uint16_t>(paValue);
  mData[index] = static_cast<uint8_t>(value & 0xFF);
  mData[index + 1] = static_cast<uint8_t>(value >> 8);
  mMask[index] = 0xFF;
  mMask[index + 1] = 0xFF;
}

} // namespace forte::powerlink
