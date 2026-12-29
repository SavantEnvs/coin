// SCXML document parser + state machine start-up: ScXML::readBuffer, initialize, event queue.
#include <cstdint>
#include <Inventor/SbByteBuffer.h>
#include <Inventor/scxml/ScXML.h>
#include <Inventor/scxml/ScXMLStateMachine.h>
#include "coin_init.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { coin_fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  if (size > 65536) return -1;
  ScXMLStateMachine * sm = ScXML::readBuffer(SbByteBuffer(size, data));
  if (!sm) return 0;
  sm->initialize();
  sm->queueEvent(SbName("fuzz.event"));
  sm->processEventQueue();
  delete sm;
  return 0;
}
