/*******************************************************************************
 * Copyright (c) 2012 AIT, ACIN, fortiss GmbH, HR Agrartechnik GmbH
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * http://www.eclipse.org/legal/epl-2.0.
 *
 * SPDX-License-Identifier: EPL-2.0
 *
 * Contributors:
 *   Filip Andren, Alois Zoitl - initial API and implementation and/or initial documentation
 *   Franz Höpfinger - migration to openPOWERLINK V2, C interface for the function blocks
 *******************************************************************************/
#ifndef _EPLWRAPPER_H_
#define _EPLWRAPPER_H_

#include "powerlink_api.h"
#include "forte/util/singlet.h"
#include "forte/arch/forte_sync.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>

namespace forte::powerlink {

/*! \brief openPOWERLINK MN stack on Linux and Windows
 *
 * Implements the C interface of powerlink_api.h. The function blocks must not use this class directly.
 */
// cppcheck-suppress noConstructor
class CEplStackWrapper {
    DECLARE_SINGLETON(CEplStackWrapper)

  public:
    /*! \brief Blocking of real-time signals
     *
     *  This must be called in main.cpp before the event execution thread is started
     */
    static void eplMainInit();

    plk_api_result_t start(const char *paCdcFile, const char *paEthDeviceName, uint32_t paSizeToNet, uint32_t paSizeFromNet);

    plk_api_result_t stop();

    plk_api_result_t getState(uint8_t *paNmtState, bool *paOperational) const;

    plk_api_result_t read(uint32_t paPiOffset, void *paDst, uint16_t paSize);

    plk_api_result_t write(uint32_t paPiOffset, const void *paSrc, const void *paMask, uint16_t paSize);

    int addCycleListener(void (*paCallback)(void *), void *paParam);

    void removeCycleListener(int paId);

    //! Called by the stack on every cycle: exchanges the process images and calls the cycle listeners
    int onSync();

    //! Called by the stack on NMT state changes of the managing node
    void setNmtState(uint8_t paState) {
      mNmtState = paState;
    }

    //! Called by the stack on NMT state changes of the managed nodes
    void setOperational() {
      mOperational = true;
    }

  private:
    struct SCycleListener {
        void (*mCallback)(void *){nullptr};
        void *mParam{nullptr};
    };
    static constexpr size_t scmMaxCycleListeners = 64;

    /*! \brief Select the network interface given by the user
     *
     * paEthDeviceName may be a MAC address (e.g., 00-11-22-33-44-55 or 00:11:22:33:44:55),
     * an interface name (e.g., eth0) or a part of the interface description.
     *
     * \return true if an interface was found, the system name is stored in paDevName
     */
    static bool selectNetworkInterface(const char *paEthDeviceName, char *paDevName, size_t paDevNameSize);

    plk_api_result_t stopUnlocked();

    void releaseResources();

    //! the process images of the application, owned by the stack; guarded by mImageSync
    char *mImageToNet{nullptr};
    char *mImageFromNet{nullptr};
    uint32_t mSizeToNet{0};
    uint32_t mSizeFromNet{0};

    std::atomic<uint8_t> mNmtState{0};
    std::atomic<bool> mOperational{false};
    bool mStackCreated{false};

    std::array<SCycleListener, scmMaxCycleListeners> mCycleListeners;

    //! the stack keeps a pointer to the CDC file name, so the wrapper owns the string
    std::string mCdcFilename;

    //! guards the application process images
    arch::CSyncObject mImageSync;
    //! guards the cycle listeners
    arch::CSyncObject mListenerSync;
    //! serializes stack start up and shut down
    arch::CSyncObject mInitSync;
};

} // namespace forte::powerlink

#endif
