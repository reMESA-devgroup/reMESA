# SGX535 technical map

[Documentation home](README.md) · [Mesa/Gallium records](phase9/README.md) · [Full document catalog](DOCUMENT-CATALOG.md)

These are starting points by subsystem. Follow each report's date and scope; a worked example is not a general hardware or API guarantee.

| Subsystem | Start here |
| --- | --- |
| Architecture and platform | [Early rendering pipeline](PROJECT-OVERVIEW.md), [Poulsbo integration](poulsbo-architecture.md), [memory map](poulsbo-memory-map.md), [historical ABI](poulsbo-historical-abi.md). |
| GPU address spaces and ownership | [MMU/BIF](mmu-bif.md), [GEM lifetime](private-gem-lifetime.md), [private backing and sessions](https://github.com/reMESA-devgroup/reMESA/blob/7068bd04c697b1818f3c2bb65984d201b9189d3e/docs/private-backing-session.md). |
| PDS, USSE and shader launch | [USE/USSE background](usse.md), [PDS execution contract](phase9/PDS-EXECUTION-CONTRACT-20261018.md), [native scene program images](https://github.com/reMESA-devgroup/reMESA/blob/7068bd04c697b1818f3c2bb65984d201b9189d3e/docs/native-scene-pds-images.md), [fragment fetch](native-scene-fragment-fetch.md). |
| Scene state, depth and reuse | [Scene packet](general-scene-packet.md), [admission](https://github.com/reMESA-devgroup/reMESA/blob/7068bd04c697b1818f3c2bb65984d201b9189d3e/docs/general-scene-admission.md), [depth finalization](general-scene-depth-finalization.md), [DPM reuse contract](general-dpm-reuse-contract.md). |
| Texture state and sampling | [Descriptor encoding](phase9/TEXTURE-STATE-ENCODER-20261028.md), [secondary PDS](phase9/TEXTURE-SECONDARY-PDS-20261028.md), [sampling evidence and limits](phase9/TEXTURE-SMP-ORACLE-20261028.md). |
| Mesa, OpenGL and presentation | [Gallium/OpenGL bring-up](phase9/GALLIUM-OPENGL-20261021.md), [desktop integration checkpoint](phase9/DESKTOP-INTEGRATION-20261028.md), [PRIME presentation checkpoint](phase9/PRIME-PRESENTATION-20261028.md). |
| 2D and video | [Physical 2D copy results](phase9/TWOD-PHYSICAL-COPY-20261028.md), [2D retirement](owned-twod-retirement.md), [historical firmware notes](firmware.md). |
| Kernel portability and upstream | [Portability notes](kernel-portability.md), [historical kernel RFC](rfc/sgx535-kernel-rfc.md). |
| Power and recovery | [Power/reset background](poulsbo-power-reset.md), [power admission](https://github.com/reMESA-devgroup/reMESA/blob/7068bd04c697b1818f3c2bb65984d201b9189d3e/docs/private-power-admission.md), [historical recovery plan](recovery-plan.md). |

SGX544 is a separate effort: [project notes](../projects/sgx544/README.md).
