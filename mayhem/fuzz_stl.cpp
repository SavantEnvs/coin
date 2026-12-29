// STL (ASCII and binary) loader: SoSTLFileKit::readFile on a scratch file, then convert().
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include <Inventor/annex/ForeignFiles/SoSTLFileKit.h>
#include <Inventor/nodes/SoSeparator.h>
#include "coin_init.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
  coin_fuzz_init();
  // SoNodeKit::init() already registers SoSTLFileKit; a second initClass() asserts.
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  const char * tmp = getenv("TMPDIR");
  std::string path = std::string(tmp ? tmp : "/tmp") + "/coin-stl-XXXXXX";
  int fd = mkstemp(&path[0]);
  if (fd < 0) return 0;
  size_t off = 0;
  while (off < size) {
    ssize_t n = write(fd, data + off, size - off);
    if (n <= 0) break;
    off += (size_t)n;
  }
  close(fd);

  SoSTLFileKit * kit = new SoSTLFileKit;
  kit->ref();
  if (kit->readFile(path.c_str())) {
    SoSeparator * sep = kit->convert();
    if (sep) { sep->ref(); sep->unref(); }
  }
  kit->unref();
  unlink(path.c_str());
  return 0;
}
