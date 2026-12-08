/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
/* Include after the product's typed wire writer. */
static inline void ph_power_sample_write(ph_writer *w, double watts, bool valid,
                                         uint32_t age, uint32_t interval)
{
    phw_begin(w, "power_sample", false);
    if (valid) {
        phw_number(w, "watts", watts);
        phw_u32(w, "age_ms", age);
    } else {
        phw_null(w, "watts");
        phw_null(w, "age_ms");
    }
    phw_u32(w, "report_interval_ms", interval);
    phw_end(w);
}
