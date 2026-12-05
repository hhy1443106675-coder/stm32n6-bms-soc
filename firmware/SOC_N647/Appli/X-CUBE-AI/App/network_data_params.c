/**
  ******************************************************************************
  * @file    network_data_params.c
  * @author  AST Embedded Analytics Research Platform
  * @date    2025-12-23T21:37:13+0800
  * @brief   AI Tool Automatic Code Generator for Embedded NN computing
  ******************************************************************************
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  ******************************************************************************
  */

#include "network_data_params.h"


/**  Activations Section  ****************************************************/
ai_handle g_network_activations_table[1 + 2] = {
  AI_HANDLE_PTR(AI_MAGIC_MARKER),
  AI_HANDLE_PTR(NULL),
  AI_HANDLE_PTR(AI_MAGIC_MARKER),
};




/**  Weights Section  ********************************************************/
AI_ALIGNED(32)
const ai_u64 s_network_weights_array_u64[229] = {
  0xbe8dc8593f498b6fU, 0x3fb7deb33fbc7b74U, 0xc0057f21bfe0e39cU, 0xbecc527a3f700d20U,
  0x3f65fcc63f431521U, 0xbd1d65d13e5ce4e4U, 0xbea22530bfc79884U, 0xbd8ef5793f507c7bU,
  0x3e5ef81f3c83b47cU, 0x3fd69c39be7a8dd2U, 0x3f012c7ebf331007U, 0x3d69dceebf03785cU,
  0x3f2b87663f685283U, 0x3d5b4615be787b74U, 0x3f702d513e2426c6U, 0xbe66a1c33f0d06d5U,
  0xbf3f0e2abf2440e6U, 0x3f76b35ebf7bc0c0U, 0x3efb0d35bf54fde7U, 0x3efb2376bf94aedaU,
  0x3eda4fb9bfaa2c8eU, 0x40297e3ebf3a8519U, 0xbf42ac27bfa29f37U, 0xbeb57a9a3e971043U,
  0xbfcd97f03e5a525fU, 0x3d0c42ebbe6d7a98U, 0x3ec937a9bff6b4dbU, 0xbb8e86513e20e547U,
  0x3f1976253b54f243U, 0x3f056f1d3f8754e1U, 0xbe1333623f9e2398U, 0x3faa3bf4bf3954aeU,
  0x3f6fae4fc0074809U, 0x3f33536ebec273e1U, 0x3f2cc030bea03d64U, 0x3dae82e03d1a09f6U,
  0x3d65f686bff85d7fU, 0x3e856077bf184fc4U, 0xbeee7858bd451e28U, 0xc010966e403e22c8U,
  0x3eba7402bee1cae6U, 0x3ef5c472bf88846aU, 0x3f9c83a9bfd2cd30U, 0xbe85e8cebf287c0dU,
  0xbe7d61d8bf9777b2U, 0x3f18201dbfb96882U, 0xbf8198a93e2d79feU, 0xbf7fb0963fdd6b71U,
  0x3e0165ab3f7502baU, 0x3f8ca806be4b4d2bU, 0x3eb14346bf8bc3daU, 0xbf658549bf51e277U,
  0x3ea1710f3f00a571U, 0xbf025bec3ef3b787U, 0x3f163383bf8de4f9U, 0x3e3f6b1bbe021d4bU,
  0x3e47cc8640202848U, 0x401db0ecbeb7133aU, 0xbe728cb6be917bc0U, 0xbfc04a02bf6bbfdfU,
  0xbf2179f7bfcef700U, 0x3ff65113c0183b7bU, 0x3fd5adc2bcd68216U, 0xbdaa9d6bbfbbced6U,
  0xc002ca41bf3e7d01U, 0x3eb6c7cc3fe76c9fU, 0x3e57baa83ee3eadaU, 0xbe5bad8fbfa24a36U,
  0xbf0a6906bf9d29c6U, 0xbe2e6fafbf8093bcU, 0xbfc72d4abfd71536U, 0xbeb682dbc007dda7U,
  0xbf20fdcbbde1f3e7U, 0x3f16dc0fbe83c33bU, 0x3efd2d293f68d67fU, 0x3f35c6f9bf1778c6U,
  0xbdd783cf3e96f7e1U, 0xbeb9660cbef386fbU, 0xbedf5ef7bf6f2b37U, 0x3d470fd53edd9a86U,
  0xbf582dbdbe9727d7U, 0xbeb75517bee0ef1fU, 0x3de8dd56c014ca50U, 0xbefed4dc40255946U,
  0x3eb2cea3c0bd3ba0U, 0x3f6a0677be2a5e16U, 0xbe84475bbfad47b9U, 0xc0575bc7bef1b950U,
  0xbf642f8ebf074628U, 0xbf0ed81dbffcd023U, 0xc08f50f3bf999087U, 0xc04882eabf2fc1a8U,
  0xbfaf2145bfe67e8dU, 0x3f1aa6753fcf6c61U, 0xc001245abf9bff84U, 0xbf1391f23f8095a5U,
  0xbfb27a20bec65276U, 0xbf0833e03d53d0ffU, 0x3e25fdf8be399e53U, 0xbe30b011beb14a4bU,
  0x3eac2b21bf45847dU, 0x3f173cbe3dc5eec9U, 0x3e182ca0bd8ed968U, 0x3f1615b33f26c1d8U,
  0x3e6a7280bec9ae03U, 0xbf79c1c03f41b46fU, 0xbf931d893e1de0f5U, 0xbee0b419406b6b0fU,
  0x3d09491f3fee637fU, 0xbf0c3a85bf71d8d0U, 0x3f09db6a3f27554eU, 0x3d3bfe423e75bb87U,
  0xbf2f93f53f4fa9e7U, 0xbe98b23d3e14568cU, 0x3e57325abf1c2712U, 0xbf55efc2be834c76U,
  0xbf015ffe3f2fdb50U, 0xbe1da0b2be4f9406U, 0x3fa6bbd7bf8374dfU, 0x3e7c66b6bfe1fafeU,
  0xbd2f437a3f34dff4U, 0x3f3f56f2bdef8526U, 0x3f1293503cf4dbdfU, 0xbe0e5f93bc64dc14U,
  0xbee03bfd3dcb9a4eU, 0x3edf1ea53ea4cd4dU, 0xbe5dcdca3da24af3U, 0xbc6f75fcbe131e05U,
  0x3ddd01153e43e82eU, 0xbca391a23dc4f532U, 0x3e226946be0fe016U, 0xbec33bf73e9a0d36U,
  0x3f7e8157bdfe192eU, 0xbee57f16402f57b3U, 0xbf1abb643da45946U, 0x3f777912bfd27508U,
  0x3f0b6bb2c02bfb36U, 0x406f73cfbcd8fb81U, 0xc0e1c3a33e4aef80U, 0xc0a490953f5fa45cU,
  0xbf1cca86bfa1afbaU, 0xbf40b930bf1df86eU, 0x3f1a247b3fb1bf9fU, 0xbf61b2babf9ce6f3U,
  0x3e0ef4453f5b7fa3U, 0x3f6e3ee4bebce4a7U, 0xbe72ea36bf798027U, 0xc04fc218be22d3d8U,
  0xbf72f714beaa0c7eU, 0xbe9a3e33bfe5e636U, 0xc096d873bfb619e9U, 0xc02f6eddbca1c18eU,
  0x3ef31358bfdb8233U, 0x3ed08ebe3fcec906U, 0xc01aadc2bf5908bcU, 0xbf2233193f7134d6U,
  0x3dfaedd1c18ea881U, 0xbf49a1b33e8a9dd2U, 0xbc99bbacbf34f069U, 0xbf30c2543e2e6ee7U,
  0xbf66c990bdc7c92bU, 0xbed303773e3505d1U, 0x3e8f9f173efcda07U, 0xbccebd65bcf366f2U,
  0x3f349dd2be8a68b4U, 0x3f0ecfd23f24c783U, 0xbec444aabe0acfacU, 0x3f01e5e0be6373e6U,
  0xbe84fbfbbf260495U, 0x3f19a7a540d5f609U, 0xc0817505bdb232e3U, 0x3ecdb6c43e30baabU,
  0x3fa76218bda62b0fU, 0x402e7a5cbe81d0b5U, 0xbf0701c4beaf6ed9U, 0x3ebdda4e3ed69600U,
  0xbdf523ee3efcdbbcU, 0xbf2193a9be5070d0U, 0x3f09f202bf121001U, 0xbfa0217640062073U,
  0xbf5eea0bbfc338acU, 0xc05b88bdbe30e4b3U, 0xbd3b6d0fbf314fa7U, 0xc02ead1bbedb40c7U,
  0x3fdff0cfbfac74bcU, 0x3c99d651bf9a593bU, 0x3df839423eed17a2U, 0x3f05b6fac02ecfe9U,
  0xbfbc9f223f2cbca8U, 0xbeaa6783c019a6c3U, 0xbf8bd2803f3060a8U, 0xbe9e97503e2a125aU,
  0xbf8831f4be6e8456U, 0xc01e274d3e7d4dfeU, 0xbea192f1bf001c17U, 0xc02f4480bdc6f2d8U,
  0x3fd627adbf97da17U, 0xbe7b7805bf84e3a8U, 0xbe29f67a3e8e3881U, 0x3e902062c0a5a327U,
  0xc07b91cf3f2ffea0U, 0xbed34826c0049ab4U, 0xbf95f9693ee60508U, 0xbd9bf584be074e5fU,
  0x3f3f6addbf7e2770U, 0x3f1681293e62d697U, 0xbf1f129abf2ace38U, 0xbefb50af3f04846eU,
  0xbf62c9efbdf13fd2U, 0xbf498d523db2484cU, 0x3f89cc093ecb1d06U, 0xbe8223b3be264ab4U,
  0x3e8275c9bf0f07e5U, 0x3ef2a9d13ebf56f7U, 0xbedfd7bcbe38dd80U, 0x3fe54d62c0835c05U,
  0x3edc36f2be63c1d3U, 0x3e7215a1be9dbdcdU, 0xc03a80a83b3e6630U, 0x3f565db63eb61a52U,
  0xbeaaf234bf561caeU, 0x3f5a8e36be8cb867U, 0x3e8225103d3e9fd4U, 0xbca7fe9b3ccaaeebU,
  0xbd98b2773dfa6c51U, 0xbd8cbe61be88e22aU, 0x3f046e13bda31281U, 0x3d466fa5bf025535U,
  0x3e4b2be6U,
};


ai_handle g_network_weights_table[1 + 2] = {
  AI_HANDLE_PTR(AI_MAGIC_MARKER),
  AI_HANDLE_PTR(s_network_weights_array_u64),
  AI_HANDLE_PTR(AI_MAGIC_MARKER),
};

