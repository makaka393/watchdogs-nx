// Watch Dogs (2026-12-30): the game's setjmp and longjmp, for the errors of its Lua scripts.
//
// The game runs every script inside lua_pcall. A script error (pairs(nil), a call of something that is not there) throws with the
// CRT's longjmp back to luaD_rawrunprotected, the one place that calls setjmp; the script's call ends and the game goes on. The
// generator was never told these two addresses, so both were recompiled as plain functions: longjmp came back to its caller, Lua took
// the error for an unprotected one and called exit(1), and exit waited for ever for a thread that no one ends (the game stood still).
//
// tools/script_errors.py puts these into the generated code. The guest's jmp_buf keeps the address of the host's, so there is no list and
// no thread_local; the frame that made it takes it back when it returns.
#pragma once

#include <csetjmp>
#include <cstdint>

#include <rex/ppc/context.h>

struct RexGuestJump {
  RexGuestJump(PPCContext& ctx, uint8_t* base);  // r3: the guest's jmp_buf
  ~RexGuestJump();
  RexGuestJump(const RexGuestJump&) = delete;
  RexGuestJump& operator=(const RexGuestJump&) = delete;
  void Back(PPCContext& ctx) const;  // after the longjmp: the registers as they were at the setjmp, r3 the longjmp's value

  jmp_buf host;
  int32_t value = 0;

 private:
  uint8_t* key_;
  PPCContext saved_;
};

// r3 the guest's jmp_buf, r4 the value. Comes back only when no setjmp made this jmp_buf.
void RexGuestLongjmp(PPCContext& ctx, uint8_t* base);
// The text of a script error as the game put it together.
void RexScriptError(const uint8_t* text);
// watchdogs_script_error_test_s: true once every so many seconds, for the argument check that is to fail then.
bool RexScriptErrorDue();
