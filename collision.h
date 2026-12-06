#pragma once

#include "rope.h"

namespace rope {

std::optional<Vec> resolvePlatform(Particle& point);
Vec resolveRoom(Particle& point);
bool isSupport(Vec normal);
void respondToContacts(Vec& velocity, Vec incoming, const Contacts& contacts);

}
