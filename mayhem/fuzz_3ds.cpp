// 3D Studio importer (src/3ds) via SoDB::readAll. SoDBP::is3dsFile() only dispatches on a leading
// "MM" (0x4d4d) chunk id; inputs without it never reach the loader and are rejected.
#include <cstdint>
#include <Inventor/SoInput.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/actions/SoGetBoundingBoxAction.h>
#include <Inventor/SbViewportRegion.h>
#include "coin_init.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { coin_fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  if (size < 2 || data[0] != 0x4d || data[1] != 0x4d) return -1;
  SoInput in;
  in.setBuffer(data, size);
  SoSeparator * root = SoDB::readAll(&in);
  if (!root) return 0;
  root->ref();
  SoGetBoundingBoxAction bba(SbViewportRegion(64, 64));
  bba.apply(root);
  root->unref();
  return 0;
}
