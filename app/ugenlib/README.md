# The ugen library's C++ (generated)

One `u_<name>_static.cpp` per def of the ugen library
(`lang/modules/ugenlib/`), written by synthc in static mode. They are
checked in so that one configure builds the apps with the library linked
in (`TZPL_BUILD_UGENLIB`, on by default), with or without a C++ compiler
at run time. Do not edit them: regenerate with

    tools/ugenlib/gen_cpp.sh

after changing a ugen, the library, or synthc's code generation.
`integration-tests/run_ugenlib_cpp_test.sh` fails while they are stale.
