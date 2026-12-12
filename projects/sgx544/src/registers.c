#include "sgx544/registers.h"

static const struct sgx544_register_description observed_registers[] = {
    {
        .offset = 0x8ac8u,
        .observed_value = 1u,
        .width_bits = 32u,
        .evidence = SGX544_EVIDENCE_INFERRED,
        .name = "CCB submission doorbell candidate",
        .source = "pvrsgx.ko, SGXScheduleCCBCommand, ELF .text+0x2bc27",
        .note = "Static kernel write; report classifies doorbell role as high-confidence inference."
    },
    {
        .offset = 0x8ac0u,
        .observed_value = 1u,
        .width_bits = 32u,
        .evidence = SGX544_EVIDENCE_CONFIRMED_STATIC,
        .name = "SGX initialization write",
        .source = "pvrsgx.ko, SGXInitialise, ELF .text+0x2a073",
        .note = "Observed write value only; semantic label is intentionally neutral."
    }
};

/* Public SGX544MP/A83T references use the core-relative map published at
 * linux-sunxi.org/SGX544MP/Registers. These entries are not P5200 offsets. */
static const struct sgx544_register_description public_candidates[] = {
    {
        .offset = 0x0024u, .observed_value = 0, .width_bits = 32u,
        .evidence = SGX544_EVIDENCE_PUBLIC_REFERENCE,
        .name = "CORE_REVISION",
        .source = "linux-sunxi.org/SGX544MP/Registers; PVRSGX_hwdoc Release 1.0",
        .note = "Candidate core-relative offset for SGX544MP/A83T; not validated on P5200."
    },
    {
        .offset = 0x0080u, .observed_value = 0, .width_bits = 32u,
        .evidence = SGX544_EVIDENCE_PUBLIC_REFERENCE,
        .name = "SOFT_RESET",
        .source = "linux-sunxi.org/SGX544MP/Registers; PVRSGX_hwdoc Release 1.0",
        .note = "Public reference only; do not use for P5200 initialization without validation."
    },
    {
        .offset = 0x0ac0u, .observed_value = 0, .width_bits = 32u,
        .evidence = SGX544_EVIDENCE_PUBLIC_REFERENCE,
        .name = "EVENT_KICK2",
        .source = "linux-sunxi.org/SGX544MP/Registers; PVRSGX_hwdoc Release 1.0",
        .note = "Public SGX544MP/A83T table; P5200's 0x8ac0 write is a separate observation."
    },
    {
        .offset = 0x0ac4u, .observed_value = 0, .width_bits = 32u,
        .evidence = SGX544_EVIDENCE_PUBLIC_REFERENCE,
        .name = "EVENT_KICKER",
        .source = "linux-sunxi.org/SGX544MP/Registers; PVRSGX_hwdoc Release 1.0",
        .note = "Public reference only; P5200 mapping relation is unknown."
    },
    {
        .offset = 0x0ac8u, .observed_value = 0, .width_bits = 32u,
        .evidence = SGX544_EVIDENCE_PUBLIC_REFERENCE,
        .name = "EVENT_KICK0",
        .source = "linux-sunxi.org/SGX544MP/Registers; PVRSGX_hwdoc Release 1.0",
        .note = "Public table differs by 0x8000 from P5200's observed 0x8ac8 offset."
    }
};

#define PUBLIC_BIT(reg, bit, field_name, field_note) \
    { .register_offset = reg, .lsb = bit, .width = 1u, \
      .name = field_name, \
      .source = "PVRSGX_hwdoc Release 1.0, SGX544MP/A83T register table", \
      .note = field_note }

static const struct sgx544_bitfield_description public_bitfields[] = {
    { .register_offset = 0x0024u, .lsb = 24u, .width = 8u,
      .name = "CORE_REVISION_DESIGNER",
      .source = "PVRSGX_hwdoc Release 1.0, CORE_REVISION",
      .note = "Public reference field; no P5200 readback is available." },
    { .register_offset = 0x0024u, .lsb = 16u, .width = 8u,
      .name = "CORE_REVISION_MAJOR",
      .source = "PVRSGX_hwdoc Release 1.0, CORE_REVISION",
      .note = "Public reference field; no P5200 readback is available." },
    { .register_offset = 0x0024u, .lsb = 8u, .width = 8u,
      .name = "CORE_REVISION_MINOR",
      .source = "PVRSGX_hwdoc Release 1.0, CORE_REVISION",
      .note = "Public reference field; no P5200 readback is available." },
    { .register_offset = 0x0024u, .lsb = 0u, .width = 8u,
      .name = "CORE_REVISION_MAINTENANCE",
      .source = "PVRSGX_hwdoc Release 1.0, CORE_REVISION",
      .note = "Public reference field; no P5200 readback is available." },
    PUBLIC_BIT(0x0080u, 19u, "SOFT_RESET_DCU_L0L1_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 18u, "SOFT_RESET_DCU_L2_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 17u, "SOFT_RESET_TA_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 16u, "SOFT_RESET_IDXFIFO_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 15u, "SOFT_RESET_USE_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 14u, "SOFT_RESET_TEX_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 13u, "SOFT_RESET_ITR_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 11u, "SOFT_RESET_UCACHEL2_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 10u, "SOFT_RESET_TCU_L2_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 9u, "SOFT_RESET_PBE_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 8u, "SOFT_RESET_PDS_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 7u, "SOFT_RESET_TSP_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 6u, "SOFT_RESET_ISP2_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 5u, "SOFT_RESET_ISP_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 4u, "SOFT_RESET_MTE_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 3u, "SOFT_RESET_TE_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 2u, "SOFT_RESET_DPM_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 1u, "SOFT_RESET_VDM_RESET", "Public reference field."),
    PUBLIC_BIT(0x0080u, 0u, "SOFT_RESET_BIF_RESET", "Public reference field.")
};

const struct sgx544_register_description *
sgx544_registers(size_t *count)
{
    if (count != NULL)
        *count = sizeof(observed_registers) / sizeof(observed_registers[0]);
    return observed_registers;
}

const struct sgx544_register_description *
sgx544_public_register_candidates(size_t *count)
{
    if (count != NULL)
        *count = sizeof(public_candidates) / sizeof(public_candidates[0]);
    return public_candidates;
}

const struct sgx544_bitfield_description *
sgx544_public_bitfield_candidates(size_t *count)
{
    if (count != NULL)
        *count = sizeof(public_bitfields) / sizeof(public_bitfields[0]);
    return public_bitfields;
}
