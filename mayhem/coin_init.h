// Shared one-time Coin initialisation for the harnesses (called from LLVMFuzzerInitialize).
#pragma once
#include <Inventor/SoDB.h>
#include <Inventor/SoInteraction.h>
#include <Inventor/nodekits/SoNodeKit.h>

static inline void coin_fuzz_init(void)
{
  SoDB::init();
  SoNodeKit::init();
  SoInteraction::init();
}
