// Known-answer functional oracle for Coin (built by build.sh with the project's NORMAL flags,
// run by test.sh). Each check parses a fixed input and asserts concrete values.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/SoOutput.h>
#include <Inventor/SoInteraction.h>
#include <Inventor/nodekits/SoNodeKit.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/actions/SoWriteAction.h>
#include <Inventor/actions/SoGetBoundingBoxAction.h>
#include <Inventor/actions/SoGetPrimitiveCountAction.h>
#include <Inventor/actions/SoToVRML2Action.h>
#include <Inventor/VRMLnodes/SoVRMLGroup.h>
#include <Inventor/SbByteBuffer.h>
#include <Inventor/scxml/ScXML.h>
#include <Inventor/scxml/ScXMLStateMachine.h>
#include <Inventor/scxml/ScXMLElt.h>
#include <Inventor/C/XML/document.h>
#include <Inventor/C/XML/element.h>

static int passed = 0, failed = 0;
static void check(bool ok, const char * name)
{
  printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
  if (ok) passed++; else failed++;
}

static SoSeparator * parse(const std::string & s)
{
  SoInput in;
  in.setBuffer(s.data(), s.size());
  SoSeparator * r = SoDB::readAll(&in);
  if (r) r->ref();
  return r;
}

int main()
{
  SoDB::init(); SoNodeKit::init(); SoInteraction::init();

  // Inventor ASCII: a translated 2x4x6 cube. Bounding box and primitive count are known.
  SoSeparator * r = parse("#Inventor V2.1 ascii\nSeparator { Translation { translation 10 0 0 } "
                          "Cube { width 2 height 4 depth 6 } }\n");
  check(r != NULL, "iv: parse");
  if (r) {
    SoGetBoundingBoxAction bba(SbViewportRegion(100, 100));
    bba.apply(r);
    SbVec3f mn, mx; bba.getBoundingBox().getBounds(mn, mx);
    check(mn == SbVec3f(9, -2, -3) && mx == SbVec3f(11, 2, 3), "iv: bounding box 9,-2,-3 .. 11,2,3");
    SoGetPrimitiveCountAction pca; pca.apply(r);
    check(pca.getTriangleCount() == 12, "iv: cube has 12 triangles");
    check(r->getNumChildren() == 2 && r->getChild(0)->isOfType(SoTranslation::getClassTypeId()) && r->getChild(1)->isOfType(SoCube::getClassTypeId()), "iv: structure");

    // ASCII write must contain the field values we put in.
    char * buf = (char *)malloc(1024); size_t sz = 1024;
    SoOutput out; out.setBuffer(buf, sz, realloc);
    SoWriteAction wa(&out); wa.apply(r);
    void * ob; size_t os; out.getBuffer(ob, os);
    std::string text((char *)ob, os); free(ob);
    check(text.find("Cube") != std::string::npos && text.find("width 2") != std::string::npos &&
          text.find("translation 10 0 0") != std::string::npos, "iv: ASCII write round trip");
    // And the written text must parse back to the same bounding box.
    SoSeparator * r2 = parse(text);
    bool same = false;
    if (r2) {
      SoGetBoundingBoxAction b2(SbViewportRegion(100, 100)); b2.apply(r2);
      same = b2.getBoundingBox().getMin() == mn && b2.getBoundingBox().getMax() == mx;
      r2->unref();
    }
    check(same, "iv: reparse of written text keeps bbox");

    SoToVRML2Action v2; v2.apply(r);
    SoVRMLGroup * g = v2.getVRML2SceneGraph();
    check(g != NULL && g->getNumChildren() >= 1, "iv: SoToVRML2Action produces a group");
    r->unref();
  }

  // Malformed input is rejected.
  SoSeparator * trunc = parse("#Inventor V2.1 ascii\nSeparator { Cube { width ");
  if (trunc) trunc->unref();
  SoSeparator * bad = parse("#Inventor V2.1 ascii\nBogusNode { }\n");
  check(bad == NULL, "iv: unknown node rejected");
  if (bad) bad->unref();

  // VRML97.
  SoSeparator * w = parse("#VRML V2.0 utf8\nShape { geometry Box { size 2 2 2 } }\n");
  check(w != NULL, "vrml: parse");
  if (w) {
    SoGetBoundingBoxAction bba(SbViewportRegion(100, 100)); bba.apply(w);
    SbVec3f mn, mx; bba.getBoundingBox().getBounds(mn, mx);
    check(mn == SbVec3f(-1, -1, -1) && mx == SbVec3f(1, 1, 1), "vrml: box bbox -1..1");
    w->unref();
  }
  SoSeparator * wp = parse("#VRML V2.0 utf8\nPROTO Big [ field SFVec3f s 1 1 1 ] { Shape { geometry Box { size IS s } } }\n"
                           "Big { s 4 4 4 }\n");
  check(wp != NULL, "vrml: PROTO with IS");
  if (wp) {
    SoGetBoundingBoxAction bba(SbViewportRegion(100, 100)); bba.apply(wp);
    SbVec3f mn, mx; bba.getBoundingBox().getBounds(mn, mx);
    check(mx == SbVec3f(2, 2, 2), "vrml: PROTO IS maps size 4 -> half-extent 2");
    wp->unref();
  }
  SoSeparator * badis = parse("#VRML V2.0 utf8\nPROTO P [ field SFFloat f 1 ] { Shape { geometry Box { nosuchfield IS f } } }\nP { }\n");
  check(badis == NULL, "vrml: invalid IS mapping rejected");
  if (badis) badis->unref();

  // XML DOM.
  const char xml[] = "<a x=\"1\"><b/><c>t</c></a>";
  cc_xml_doc * d = cc_xml_doc_new();
  bool ok = cc_xml_doc_read_buffer_x(d, xml, strlen(xml));
  check(ok, "xml: parse");
  if (ok) {
    cc_xml_elt * root = cc_xml_doc_get_root(d);
    check(root && cc_xml_elt_get_num_children(root) == 2, "xml: root has 2 children");
    cc_xml_elt * c = root ? cc_xml_elt_get_child(root, 1) : NULL;
    check(c && strcmp(cc_xml_elt_get_type(c), "c") == 0, "xml: second child is <c>");
  }
  cc_xml_doc_delete_x(d);
  cc_xml_doc * bd = cc_xml_doc_new();
  check(!cc_xml_doc_read_buffer_x(bd, "<a><b></a>", 10), "xml: mismatched tags rejected");
  cc_xml_doc_delete_x(bd);

  // SCXML.
  const char sc[] = "<scxml xmlns=\"http://www.w3.org/2005/07/scxml\" version=\"1.0\" initialstate=\"s1\">"
                    "<state id=\"s1\"><transition event=\"go\" target=\"s2\"/></state><state id=\"s2\"/></scxml>";
  ScXMLStateMachine * sm = ScXML::readBuffer(SbByteBuffer(strlen(sc), (const unsigned char *)sc));
  check(sm != NULL, "scxml: parse");
  if (sm) {
    sm->initialize();
    check(sm->getNumActiveStates() == 1 && strcmp(sm->getActiveState(0)->getXMLAttribute("id"), "s1") == 0,
          "scxml: initial state s1");
    sm->queueEvent(SbName("go"));
    sm->processEventQueue();
    check(sm->getNumActiveStates() == 1 && strcmp(sm->getActiveState(0)->getXMLAttribute("id"), "s2") == 0,
          "scxml: event go moves to s2");
    delete sm;
  }

  printf("PASSED=%d FAILED=%d\n", passed, failed);
  return failed ? 1 : 0;
}
