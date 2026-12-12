#ifndef SGX544_CAPABILITIES_H
#define SGX544_CAPABILITIES_H

#include <stdbool.h>

struct sgx544_revision_info {
    const char *marketing_name;
    const char *driver_revision;
    const char *ddk_build;
    const char *target_platform;
    const char *silicon_stepping;
    bool usse2_isa_decoded;
    bool pds_isa_decoded;
    bool physical_rendering_verified;
};

const struct sgx544_revision_info *sgx544_revision_p5200(void);

/* Until a target encoding is evidenced, no NIR opcode may be advertised as
 * lowerable. This prevents a software path being reported as GPU support. */
bool sgx544_nir_backend_has_native_lowering(const char *nir_opcode_name);

#endif
