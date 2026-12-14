#pragma once

#include <cstdint>

// The probe sites themselves, in one object file of their own: on FreeBSD,
// `dtrace -G` rewrites that object (ui/CMakeLists.txt). Plain C++, no Qt.
namespace Freesbee::ProbeSites {

bool startupEnabled();
void startup(const char *app, const char *phase);

bool frameEnabled();
void frame(const char *app, const char *window, std::uint64_t intervalNs);

bool eventEnabled();
void event(const char *app, const char *name);

} // namespace Freesbee::ProbeSites
