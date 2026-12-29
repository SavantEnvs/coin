// Parse a scene, then run Coin's conversion and traversal actions over it:
// SoToVRML2Action, SoToVRMLAction, SoCallbackAction, SoGetPrimitiveCountAction, and write back.
#include <cstdint>
#include <cstdlib>
#include <Inventor/SoInput.h>
#include <Inventor/SoOutput.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/VRMLnodes/SoVRMLGroup.h>
#include <Inventor/actions/SoToVRML2Action.h>
#include <Inventor/actions/SoToVRMLAction.h>
#include <Inventor/actions/SoWriteAction.h>
#include <Inventor/actions/SoCallbackAction.h>
#include <Inventor/actions/SoGetPrimitiveCountAction.h>
#include <Inventor/SbViewportRegion.h>
#include "coin_init.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { coin_fuzz_init(); return 0; }

static void write_to_memory(SoNode * n, SbBool vrml2)
{
  void * buf = malloc(1024);
  size_t bufsize = 1024;
  SoOutput out;
  out.setBuffer(buf, bufsize, realloc);
  if (vrml2) out.setHeaderString("#VRML V2.0 utf8");
  SoWriteAction wa(&out);
  wa.apply(n);
  void * outbuf = NULL; size_t outsize = 0;
  out.getBuffer(outbuf, outsize);
  free(outbuf);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  SoInput in;
  in.setBuffer(data, size);
  SoSeparator * root = SoDB::readAll(&in);
  if (!root) return 0;
  root->ref();

  SoGetPrimitiveCountAction pca;
  pca.apply(root);

  SoCallbackAction cba(SbViewportRegion(64, 64));
  cba.apply(root);

  SoToVRML2Action v2;
  v2.apply(root);
  SoVRMLGroup * vg = v2.getVRML2SceneGraph();
  if (vg) {
    vg->ref();
    write_to_memory(vg, TRUE);
    vg->unref();
  }

  SoToVRMLAction v1;
  v1.apply(root);
  SoNode * v1root = v1.getVRMLSceneGraph();
  if (v1root) {
    v1root->ref();
    write_to_memory(v1root, FALSE);
    v1root->unref();
  }
  root->unref();
  return 0;
}
