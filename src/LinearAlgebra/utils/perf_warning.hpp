// Warns when a Blas routine could have been expected but the Generic
// implementation is used
//
// Opt-in: compile with -DLINEARALGEBRA_WARN_FALLBACK. The message is
// written on std::cerr once per call site and per combination of
// types (a static variable of a template). Without the macro, nothing
// is generated.
//
// Only for the fallbacks that the types alone do not make obvious:
// not for int elements, conjugate, etc.
//
#pragma once

#ifdef LINEARALGEBRA_WARN_FALLBACK

#include <iostream>

#define LINEARALGEBRA_PERF_WARNING(REASON)                                        \
  do                                                                              \
  {                                                                               \
    [[maybe_unused]] static const bool warned =                                   \
        (std::cerr << "LinearAlgebra performance warning: " << REASON << '\n', true); \
  } while (false)

#else

#define LINEARALGEBRA_PERF_WARNING(REASON) \
  do                                       \
  {                                        \
  } while (false)

#endif
