// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_detail.hpp"
#include <mpfr.h>
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {

// MPFR 3 provides individual flag access, without the bulk flag API.
enum CylindricalMpfrFlag : unsigned {
    MpfrUnderflow=1u<<0, MpfrOverflow=1u<<1, MpfrNaN=1u<<2,
    MpfrInexact=1u<<3, MpfrRange=1u<<4, MpfrDivByZero=1u<<5
};
inline unsigned cylindrical_mpfr_flags() noexcept{
    unsigned flags=0;
    if(mpfr_underflow_p())flags|=MpfrUnderflow;
    if(mpfr_overflow_p())flags|=MpfrOverflow;
    if(mpfr_nanflag_p())flags|=MpfrNaN;
    if(mpfr_inexflag_p())flags|=MpfrInexact;
    if(mpfr_erangeflag_p())flags|=MpfrRange;
#if MPFR_VERSION_MAJOR>3 || (MPFR_VERSION_MAJOR==3 && MPFR_VERSION_MINOR>=1)
    if(mpfr_divby0_p())flags|=MpfrDivByZero;
#endif
    return flags;
}
inline void cylindrical_set_mpfr_flags(unsigned flags) noexcept{
    mpfr_clear_flags();
    if(flags&MpfrUnderflow)mpfr_set_underflow();
    if(flags&MpfrOverflow)mpfr_set_overflow();
    if(flags&MpfrNaN)mpfr_set_nanflag();
    if(flags&MpfrInexact)mpfr_set_inexflag();
    if(flags&MpfrRange)mpfr_set_erangeflag();
#if MPFR_VERSION_MAJOR>3 || (MPFR_VERSION_MAJOR==3 && MPFR_VERSION_MINOR>=1)
    if(flags&MpfrDivByZero)mpfr_set_divby0();
#endif
}
inline bool cylindrical_mpfr_thread_local() noexcept{
#if MPFR_VERSION_MAJOR>=3
    return mpfr_buildopt_tls_p()!=0;
#else
    return false;
#endif
}
struct CylindricalMpfrState {
    mpfr_exp_t emin=mpfr_get_emin(),emax=mpfr_get_emax();
    unsigned flags=cylindrical_mpfr_flags();
    void restore()const noexcept{
        (void)mpfr_set_emin(emin);(void)mpfr_set_emax(emax);
        cylindrical_set_mpfr_flags(flags);
    }
};

class CylindricalMpfrEnvironment {
public:
    explicit CylindricalMpfrEnvironment(const char* location):
        CylindricalMpfrEnvironment(location,"cylindrical enclosures require verifiable thread-local MPFR state"){}
    CylindricalMpfrEnvironment(const char* location,const char* tls_diagnostic):saved_(capture(location,tls_diagnostic)){
        if(mpfr_set_emin(std::min(saved_.emin,MPFR_EMIN_DEFAULT))!=0||
            mpfr_set_emax(std::max(saved_.emax,MPFR_EMAX_DEFAULT))!=0){
            saved_.restore();
            fail("NUMERIC_ENVIRONMENT_MPFR_RANGE","cannot establish the working MPFR exponent range",location);
        }
        mpfr_clear_flags();
    }
    ~CylindricalMpfrEnvironment(){saved_.restore();}
    CylindricalMpfrEnvironment(const CylindricalMpfrEnvironment&)=delete;
    CylindricalMpfrEnvironment& operator=(const CylindricalMpfrEnvironment&)=delete;
private:
    static CylindricalMpfrState capture(const char* location,const char* tls_diagnostic){
        // Other geometry callers also use MPFR. Process-global state cannot
        // be changed safely by a geometry query.
        if(!cylindrical_mpfr_thread_local())
            fail("NUMERIC_ENVIRONMENT_MPFR_TLS",tls_diagnostic,location);
        return {};
    }
    CylindricalMpfrState saved_;
};

using ScopedMpfrEnvironment=CylindricalMpfrEnvironment;
using MpfrSavedState=CylindricalMpfrState;

}

// 2026-12-02 17:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
