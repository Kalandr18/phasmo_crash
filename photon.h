#pragma once
#include "il2cpp_resolver.h"

namespace photon {
    bool ready();
    bool is_master_client();
    int  local_actor_number();
    void crash_all_others();
}