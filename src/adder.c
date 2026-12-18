/*
 * File: adder.c
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Selectable arithmetic provider and fail-closed result checks.
 * References: adder.h; adder_stub.h; app_config.h.
 */
#include "adder.h"
#include "adder_stub.h"
#include "app_config.h"
#include <errno.h>
#include <stddef.h>
/*
 * Function: stub_compute
 * Inputs: unused context, two operands, output. Output: three-bit sum calculated in C.
 */
static bool stub_compute(void *context, uint8_t a, uint8_t b, uint8_t *sum)
{
    // Adapt the original stub to the common provider signature.
    (void)context;
    return fpga_adder_stub(a, b, sum);
}
/*
 * Function: adder_stub_provider
 * Input: optional oracle checking. Output: a value object owning no resources.
 */
AdderProvider adder_stub_provider(bool verify_result)
{
    // The name and CLI banner identify that software supplies the result.
    AdderProvider provider = {stub_compute, NULL, verify_result};
    return provider;
}
/*
 * Function: adder_calculate
 * Inputs: provider, operands, output. Output: checked sum or unchanged output.
 * A transport failure, out-of-range result, or oracle mismatch returns false.
 */
bool adder_calculate(const AdderProvider *provider, uint8_t a, uint8_t b,
                     uint8_t *sum)
{
    uint8_t result = UINT8_MAX;
    // Validate before calling a transport or changing caller-owned output.
    if (provider == NULL || provider->compute == NULL || sum == NULL ||
        a > APP_OPERAND_MASK || b > APP_OPERAND_MASK) {
        errno = EINVAL;
        return false;
    }
    if (!provider->compute(provider->context, a, b, &result)) {
        errno = EIO;
        return false;
    }
    if (result > APP_MAX_SUM ||
        (provider->verify_result && result != (uint8_t)(a + b))) {
        errno = EIO;
        return false;
    }
    *sum = result;
    return true;
}
