#pragma once
#include <deque>
#include <cstddef>
#include <utility>
#include <algorithm>

namespace warva {
// Waiting arrivals do not own a parking bay or a dining table.
template<class T> class ParkingQueue {
    struct Entry { T customer; float seconds; };
    std::deque<Entry> waiting_;
public:
    static constexpr std::size_t capacity = 3;
    static constexpr float patience = 30.f;
    bool empty() const { return waiting_.empty(); }
    std::size_t size() const { return waiting_.size(); }
    void clear() { waiting_.clear(); }
    float oldestWaitLeft() const { return empty()?0.f:waiting_.front().seconds; }
    bool push(T customer) {
        if(size()>=capacity) return false;
        waiting_.push_back({std::move(customer),patience}); return true;
    }
    int tick(float dt) {
        if(dt<=0.f) return 0;
        for(auto& e:waiting_) e.seconds-=dt;
        int expired=0;
        while(!empty()&&waiting_.front().seconds<=0.f){waiting_.pop_front();++expired;}
        return expired;
    }
    bool pop(T& out) {
        if(empty()) return false;
        out=std::move(waiting_.front().customer);waiting_.pop_front();return true;
    }
};
} // namespace warva
