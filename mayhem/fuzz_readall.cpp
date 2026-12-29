// SoDB::readAll over an in-memory buffer: Inventor ASCII/binary, VRML 1/2 (by header sniffing),
// 3DS; then non-render actions on the parsed graph and ASCII + binary re-serialisation.
#include <cstdint>
#include <cstdlib>
#include <Inventor/SoInput.h>
#include <Inventor/SoOutput.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/actions/SoWriteAction.h>
#include <Inventor/actions/SoGetBoundingBoxAction.h>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/SbViewportRegion.h>
#include "coin_init.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { coin_fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  SoInput in;
  in.setBuffer(data, size);
  SoSeparator * root = SoDB::readAll(&in);
  if (!root) return 0;
  root->ref();

  SoGetBoundingBoxAction bba(SbViewportRegion(64, 64));
  bba.apply(root);

  SoSearchAction sa;
  sa.setInterest(SoSearchAction::ALL);
  sa.setType(SoSeparator::getClassTypeId());
  sa.apply(root);

  for (int binary = 0; binary < 2; binary++) {
    void * buf = malloc(1024);
    size_t bufsize = 1024;
    SoOutput out;
    out.setBuffer(buf, bufsize, realloc);
    out.setBinary(binary);
    SoWriteAction wa(&out);
    wa.apply(root);
    void * outbuf = NULL; size_t outsize = 0;
    out.getBuffer(outbuf, outsize);
    free(outbuf);
  }
  root->unref();
  return 0;
}
