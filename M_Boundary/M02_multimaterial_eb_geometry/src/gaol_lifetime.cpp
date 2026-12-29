// SPDX-License-Identifier: GPL-3.0-only
#include <cfenv>
#include <exception>

// Both IBEX's interval constants and GAOL's own startup can be the first
// caller of gaol::init. Save the environment at the actual call, independent
// of static initialization order. Cleanup can restore a math-library state
// from startup, so it must not overwrite a later host policy either.
namespace {
class HostEnvironment {
    std::fenv_t saved_;
public:
    HostEnvironment(){
        if(std::feholdexcept(&saved_)!=0)std::terminate();
    }
    ~HostEnvironment(){
        if(std::fesetenv(&saved_)!=0)std::terminate();
    }
    HostEnvironment(const HostEnvironment&)=delete;
    HostEnvironment& operator=(const HostEnvironment&)=delete;
};
} // namespace

// GNU ld --wrap on the two C++ ABI names only. Keep all libc fenv
// operations and the interval implementation itself unchanged.
extern "C" bool __real__ZN4gaol4initEi(int);
extern "C" bool __real__ZN4gaol7cleanupEv();
extern "C" bool __wrap__ZN4gaol4initEi(int debug){
    HostEnvironment host;
    return __real__ZN4gaol4initEi(debug);
}
extern "C" bool __wrap__ZN4gaol7cleanupEv(){
    HostEnvironment host;
    return __real__ZN4gaol7cleanupEv();
}

// 2026-12-27 13:51 +0800 | Kunpeng Zhong | create (Codex-assisted)
