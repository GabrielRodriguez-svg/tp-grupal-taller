#ifndef __DAY_CYCLE_H__
#define __DAY_CYCLE_H__

#include <set>
#include <string>

class DayCycle {
private:
    std::set<std::string> players;
    std::set<std::string> unconscious;
    std::set<std::string> ok;
    std::set<std::string> in_bed;

    bool all_tracked_are_in(const std::set<std::string>& group) const;

public:
    void track_player(const std::string& name);
    void untrack_player(const std::string& name);
    void set_unconscious(const std::string& name);
    bool all_unconscious() const;

    bool day_over(int minute_of_day) const;

    void give_ok(const std::string& name);
    bool all_ok() const;

    void set_in_bed(const std::string& name,
                    bool value);  // si recibe true lo acuesta, si recibe false lo levanta
    bool slept_in_bed(const std::string& name) const;  // durmió en la cama?

    void start_new_day();

    int tracked_count() const;
    int ok_count() const;
    
};

#endif  // __DAY_CYCLE_H__
