#pragma once
// A port's own runner for VU0 micro programs, such as ahead-of-time compiled code
// (tools/ports/vu1/vu1_recompile.py --unit vu0). PS2Runtime::executeVU0Microprogram, which runs every
// VU0 program (VCALLMS, VCALLMSR and VIF0 MSCAL), calls the run hook first. When it returns true it
// has run the program and updated ctx and VU0 data memory itself; the interpreter is skipped. When it
// returns false (an image it doesn't know, say) the interpreter runs as before, then the after hook
// sees the interpreter's results (a verify mode compares them with its own run from the same state).
// With no hooks installed the runtime behaves exactly as without this header.
//
// Kept out of ps2_runtime.h on purpose: that header is included by every generated file.
#include <cstdint>

struct R5900Context;

// codeGeneration is PS2Memory::getVU0CodeGeneration(): it changes whenever VU0 micro memory is
// written, so a runner can identify the image once per change instead of on every call.
using Vu0RunHook = bool (*)(R5900Context *ctx, const uint8_t *vu0Code, uint8_t *vu0Data,
                            uint64_t codeGeneration, uint32_t startPc);
using Vu0AfterInterpreterHook = void (*)(R5900Context *ctx, const uint8_t *vu0Data, uint32_t startPc);

void setVu0ProgramHooks(Vu0RunHook run, Vu0AfterInterpreterHook afterInterpreter);
