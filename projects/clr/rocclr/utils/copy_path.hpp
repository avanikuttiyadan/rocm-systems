/*
 * Copyright (c) Advanced Micro Devices, Inc., or its affiliates.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstddef>

namespace amd {

//! Facts about one linear buffer copy that pick its engine. The caller reduces the memory objects
//! to these, so every layer that routes copies (blit manager, batch copy merge) shares one rule.
struct CopyPathQuery {
  size_t size;         //!< Copy size in bytes
  bool p2pOrIpc;       //!< Source and destination have different owners: different devices, or for
                       //!< imported (VMM/IPC) memory different owning agents
  bool hostDirect;     //!< Either memory is host-direct accessible
  bool preferSdma;     //!< The copy asks for SDMA (CopyEnginePreference::SDMA)
  bool preferBlit;     //!< The copy asks for the shader (CopyEnginePreference::BLIT)
  bool singleSdmaD2D;  //!< Imported memory, both views on the same device, and that device has at
                       //!< most one same-device SDMA engine
};

//! The engine for a copy, and the work-group limit for P2P shader copies.
struct CopyPathChoice {
  bool shader;        //!< Take the shader (blit) path; otherwise SDMA
  bool limitedP2pWg;  //!< P2P/IPC copy at or below the P2P cutoff: a shader copy uses few work
                      //!< groups
};

//! Picks the shader or the SDMA path for a copy. sdmaCopyThreshold and sdmaP2pThreshold are the
//! device settings of the same names, in bytes:
//!  - A BLIT preference always takes the shader; an SDMA preference never does.
//!  - Copies at or below sdmaCopyThreshold take the shader.
//!  - Above it, copies that stay on one device (same owner, or P2P/IPC at or below
//!    sdmaP2pThreshold) take the shader when neither memory is host-direct; host-direct and large
//!    P2P/IPC copies take SDMA.
//!  - A large P2P/IPC copy over imported memory whose views sit on one device with a single
//!    same-device SDMA engine takes the shader, so concurrent copies from different streams do not
//!    serialize on that engine, unless the P2P cutoff is zero.
//! With both thresholds at zero (GPU_FORCE_BLIT_COPY_SIZE=0) only empty copies pass the size tests,
//! so host-direct and P2P/IPC copies all take SDMA, the single-engine case included; same-device
//! copies have no SDMA path and keep the shader.
inline CopyPathChoice chooseCopyPath(size_t sdmaCopyThreshold, size_t sdmaP2pThreshold,
                                     const CopyPathQuery& q) {
  // P2P/IPC copies at or below the P2P cutoff are routed like local ones.
  const bool smallP2pOrIpc = q.p2pOrIpc && q.size <= sdmaP2pThreshold;
  const bool largeP2pOrIpc = q.p2pOrIpc && !smallP2pOrIpc;
  const bool smallWithoutSdmaPreference = q.size <= sdmaCopyThreshold && !q.preferSdma;
  const bool localWithoutSdmaPreference = !largeP2pOrIpc && !q.hostDirect && !q.preferSdma;
  // A zero P2P cutoff (an explicit GPU_FORCE_BLIT_COPY_SIZE=0) asks for SDMA like an SDMA
  // preference does, so it bypasses the single-engine heuristic too.
  const bool singleSdmaD2D =
      q.singleSdmaD2D && largeP2pOrIpc && !q.hostDirect && !q.preferSdma && sdmaP2pThreshold != 0;
  return {smallWithoutSdmaPreference || localWithoutSdmaPreference || q.preferBlit || singleSdmaD2D,
          smallP2pOrIpc};
}

}  // namespace amd
