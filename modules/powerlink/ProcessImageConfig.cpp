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
#include "ProcessImageConfig.h"
#include "EplXmlReader.h"
#include "forte/util/criticalregion.h"
#include "forte/util/devlog.h"

namespace forte::powerlink {

DEFINE_SINGLETON(CProcessImageConfig);

CProcessImageConfig::CProcessImageConfig() = default;

CProcessImageConfig::~CProcessImageConfig() = default;

plk_api_result_t CProcessImageConfig::startStack(const char *paXapFile,
                                                 const char *paCdcFile,
                                                 const char *paEthDeviceName) {
  auto toNet = std::make_unique<CProcessImageMatrix>();
  auto fromNet = std::make_unique<CProcessImageMatrix>();
  CEplXmlReader xmlReader(toNet.get(), fromNet.get());
  if (paXapFile == nullptr || !xmlReader.readXmlFile(paXapFile)) {
    return PLK_API_INVALID_ARG;
  }

  const unsigned long sizeToNet = toNet->getProcessImageSize();
  const unsigned long sizeFromNet = fromNet->getProcessImageSize();
  if (!toNet->fitsInto(sizeToNet) || !fromNet->fitsInto(sizeFromNet)) {
    DEVLOG_ERROR("[powerlink] %s contains channels outside of the process image\n", paXapFile);
    return PLK_API_INVALID_ARG;
  }

  const plk_api_result_t result = plk_api_start(paCdcFile, paEthDeviceName, static_cast<uint32_t>(sizeToNet),
                                                static_cast<uint32_t>(sizeFromNet));
  if (result == PLK_API_OK) {
    util::CCriticalRegion criticalRegion(mSync);
    mToNet = std::move(toNet);
    mFromNet = std::move(fromNet);
  }
  return result;
}

bool CProcessImageConfig::getModuleChannels(const plk_api_dir_t paDir,
                                            const unsigned int paCnId,
                                            const unsigned int paModId,
                                            const unsigned int paFirstChannel,
                                            std::vector<SPowerlinkChannel> &paChannels) {
  paChannels.clear();
  util::CCriticalRegion criticalRegion(mSync);
  CProcessImageMatrix *const matrix = (paDir == PLK_API_DIR_TO_NET) ? mToNet.get() : mFromNet.get();
  if (matrix == nullptr) {
    return false;
  }
  const std::unique_ptr<CProcessImageMatrix> moduleIOs(matrix->getModuleEntries(paCnId, paModId));
  if (moduleIOs == nullptr) {
    return false;
  }
  for (unsigned int i = paFirstChannel; i < moduleIOs->getNrOfEntries(); i++) {
    const unsigned int *const entry = moduleIOs->getEntry(i);
    paChannels.push_back(SPowerlinkChannel{static_cast<uint16_t>(entry[0]), static_cast<uint32_t>(entry[1]),
                                           static_cast<uint8_t>(entry[2])});
  }
  return true;
}

} // namespace forte::powerlink
