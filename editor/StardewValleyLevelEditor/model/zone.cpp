#include "model/zone.h"

#include <algorithm>

Zone::Zone(ZoneType type): m_type(type) {}

ZoneType Zone::type() const { return m_type; }

SubZone& Zone::addSubZone(QSize size) {
    const int id = static_cast<int>(m_subZones.size()) + 1;
    m_subZones.push_back(std::make_unique<SubZone>(id, size));
    return *m_subZones.back();
}

bool Zone::removeSubZone(int id) {
    const auto it = std::find_if(m_subZones.begin(), m_subZones.end(),
                                 [id](const std::unique_ptr<SubZone>& s) { return s->id() == id; });
    if (it == m_subZones.end()) {
        return false;
    }
    m_subZones.erase(it);

    // Keep the ids consecutive: the subzones after the removed one move down by one
    for (size_t i = 0; i < m_subZones.size(); ++i) {
        m_subZones[i]->m_id = static_cast<int>(i) + 1;
    }
    return true;
}

SubZone* Zone::findSubZone(int id) {
    return const_cast<SubZone*>(static_cast<const Zone*>(this)->findSubZone(id));
}

const SubZone* Zone::findSubZone(int id) const {
    // Ids are 1..N in order, so the id is the position + 1
    if (id < 1 || id > static_cast<int>(m_subZones.size())) {
        return nullptr;
    }
    return m_subZones[id - 1].get();
}

const std::vector<std::unique_ptr<SubZone>>& Zone::subZones() const { return m_subZones; }
