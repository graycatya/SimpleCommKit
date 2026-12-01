// Compile-time guarantees for the public BLE header: no backend types leak and
// the central object stays a PImpl handle.
#include "SimpleCommKitBleCentral.h"

#include <type_traits>

using SimpleCommKit::SimpleCommKitBleCentral;

static_assert(!std::is_copy_constructible<SimpleCommKitBleCentral>::value,
              "public BLE handle must not be copyable");
static_assert(!std::is_copy_assignable<SimpleCommKitBleCentral>::value,
              "public BLE handle must not be copy-assignable");
static_assert(!std::is_move_constructible<SimpleCommKitBleCentral>::value,
              "public BLE handle has no move contract");
static_assert(sizeof(SimpleCommKitBleCentral) == sizeof(void*),
              "public BLE handle must only store the PImpl pointer");

int main() { return 0; }
