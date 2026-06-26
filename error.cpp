#include "error.h"

void kdb::ABORT() {
  std::cerr << "FATAL: \n";
  std::terminate();
}

void kdb::ABORT(const char* msg) {
  std::cerr << "FATAL: " << msg << "\n";
  std::terminate();
}
