#ifndef __DAY_CYCLE_H__
#define __DAY_CYCLE_H__

#include <set>
#include <string>

class DayCycle {
private:
    std::set<std::string> players;
    std::set<std::string> unconscious;

public:
    void track_player(const std::string& name);
    void untrack_player(const std::string& name);
    void set_unconscious(const std::string& name);
    bool all_unconscious() const;
};

#endif  // __DAY_CYCLE_H__
