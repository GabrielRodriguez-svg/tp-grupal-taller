#ifndef __MERCHANT_NAMES_H__
#define __MERCHANT_NAMES_H__

#include <optional>
#include <string>

#include "../../../common/entity/npc_type.h"

// convierte el nombre con que el cliente identifica a un comerciante en su tipo
std::optional<NpcType> merchant_from_name(const std::string& name);

#endif
