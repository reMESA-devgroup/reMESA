#include "sgx544/capabilities.h"

static const struct sgx544_revision_info p5200 = {
    .marketing_name = "PowerVR SGX544 (Series5XT; device naming from task)",
    .driver_revision = "SGX544_115",
    .ddk_build = "1.12.2701748",
    .target_platform = "Samsung GT-P5200 Android firmware",
    .silicon_stepping = "unknown from available evidence",
    .usse2_isa_decoded = false,
    .pds_isa_decoded = false,
    .physical_rendering_verified = false
};

const struct sgx544_revision_info *
sgx544_revision_p5200(void)
{
    return &p5200;
}

bool
sgx544_nir_backend_has_native_lowering(const char *nir_opcode_name)
{
    (void)nir_opcode_name;
    return false;
}
