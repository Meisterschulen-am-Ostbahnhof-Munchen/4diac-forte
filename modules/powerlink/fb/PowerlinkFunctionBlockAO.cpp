/*******************************************************************************
 * Copyright (c) 2024 AIT, HR Agrartechnik GmbH
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * http://www.eclipse.org/legal/epl-2.0.
 *
 * SPDX-License-Identifier: EPL-2.0
 *
 * Contributors:
 *   Michael Gafert - abstracted functions for better reusability
 *   Franz Höpfinger - map all channels of a module, use the C interface of the POWERLINK stack
 *******************************************************************************/

#include "PowerlinkFunctionBlockAO.h"

namespace forte::powerlink {

void PowerlinkFunctionBlockAO::executePowerlinkEvent(const TEventID paEIID,
                                                     CEventChainExecutionThread *const paECET,
                                                     TEventID scmEventINITID,
                                                     TEventID scmEventREQID,
                                                     TEventID scmEventINITOID,
                                                     TEventID scmEventCNFID,
                                                     const CIEC_BOOL &var_QI,
                                                     CIEC_BOOL &var_QO,
                                                     const CIEC_USINT &var_CNID,
                                                     const CIEC_UINT &var_MODID) {
  if (paEIID == scmEventINITID) {
    if (var_QI == true) {
      // Outputs always start with channel 0; surplus channels,
      // e.g., a trailing BitUnused of older configurations, are ignored as there is no pin for them
      initOk = mImage.init(PLK_API_DIR_TO_NET, var_CNID.getUnsignedValue(), var_MODID.getUnsignedValue(), 0);
      if (!initOk) {
        DEVLOG_ERROR("[powerlink] No module IOs for CN %u, module %u\n", var_CNID.getUnsignedValue(),
                     var_MODID.getUnsignedValue());
      }
    }

    sendOutputEvent(scmEventINITOID, paECET);
  } else if (paEIID == scmEventREQID) {
    if (var_QI == true && initOk) {
      for (TPortId i = 3; i < getFBInterfaceSpec().getNumDIs() && i - 3 < mImage.getNumChannels(); i++) {
        mImage.setInt16(i - 3, static_cast<int16_t>(static_cast<CIEC_INT *>(getDI(i))->getSignedValue()));
      }
      mImage.write();
    }
    var_QO = var_QI;
    sendOutputEvent(scmEventCNFID, paECET);
  }
}

} // namespace forte::powerlink
