#include "verification.h"

/*
 * T08 - Thaeron Conducto | Pending
 * Requires T02, T03 and T04.
 * TODO  Check both kernels against known answers, then compare every output.
 *       Reject nonfinite values. Allow error up to 1e-5f + 1e-6f * fabsf(expected).
 * Done when bad results fail with a mismatch count, first mismatch and maximum error.
 */
