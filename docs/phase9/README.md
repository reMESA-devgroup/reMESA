# Phase 9: Mesa, shaders and desktop integration

[Documentation home](../README.md) · [Technical map](../TECHNICAL-MAP.md) · [Full document catalog](../DOCUMENT-CATALOG.md)

These are dated development records, not install instructions or claims about today's build. Consult each report for its tested conditions.

## Milestones and test results

- [October 21 OpenGL draw](OPENGL-FIRST-TRIANGLE-20261021.md) and [NIR pipeline evidence](PIPELINE-NIR-PHYSICAL-20261021.md).
- [October 23 physical color/depth and lighting](DEPTH-LIGHTING-PHYSICAL-20261023.md).
- [October 27 scoped GLX runs](PHYSICAL-GLX-STATUS-20261027.md) and the [GLXGears reproduction guide](../reproduction/GLXGEARS.md).
- [November 13 development checkpoint](BETA-STATUS-20261113.md) and its [machine-readable evidence summary](BETA-STATUS-20261113.json).

## Implementation notes

- **Mesa frontend:** [integration status](MESA_INTEGRATION_STATUS.md), [OpenGL capability notes](OPENGL-CAPABILITIES.md).
- **Shaders:** [PDS shader integration](PDS-SHADER-INTEGRATION-20261018.md), [PDS encoder](PDS_ENCODER_IMPLEMENTATION.md), [USSE decoder](USSE-DECODER-CATALOG-20261028.md).
- **Textures:** [state encoding](TEXTURE-STATE-ENCODER-20261028.md), [SA upload](TEXTURE-SA-UPLOAD-20261028.md), [sampling oracle](TEXTURE-SMP-ORACLE-20261028.md).
- **Kernel and display:** [private MMU ownership](PRIVATE-MMU-OWNER-20261027.md), [desktop integration](DESKTOP-INTEGRATION-20261028.md), [physical 2D copy](TWOD-PHYSICAL-COPY-20261028.md).

For the earlier fixed-workload experiments and their original manifests, use the [Phase 8 archive](../phase8/README.md).
