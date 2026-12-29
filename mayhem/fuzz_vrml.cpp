// SoDB::readAll restricted to VRML97 documents (PROTO/EXTERNPROTO/ROUTE/IS/DEF-USE).
#include <cstdint>
#include <cstdlib>
#include <Inventor/SoInput.h>
#include <Inventor/SoOutput.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/actions/SoWriteAction.h>
#include <Inventor/actions/SoGetBoundingBoxAction.h>
#include <Inventor/SbViewportRegion.h>
#include "coin_init.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { coin_fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  SoInput in;
  in.setBuffer(data, size);
  // SoInput::isFileVRML2() is the library's own header check (the same one SoDB::readAll
  // dispatches on); inputs that are not VRML97 documents are rejected, not repaired.
  if (!in.isFileVRML2()) return -1;
  SoSeparator * root = SoDB::readAll(&in);
  if (!root) return 0;
  root->ref();
  SoGetBoundingBoxAction bba(SbViewportRegion(64, 64));
  bba.apply(root);
  void * buf = malloc(1024);
  size_t bufsize = 1024;
  SoOutput out;
  out.setBuffer(buf, bufsize, realloc);
  SoWriteAction wa(&out);
  wa.apply(root);
  void * outbuf = NULL; size_t outsize = 0;
  out.getBuffer(outbuf, outsize);
  free(outbuf);
  root->unref();
  return 0;
}
