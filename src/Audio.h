#pragma once

#include <memory>

namespace warva {
class Audio {
public:
    Audio();
    ~Audio();
    void update(bool rain, bool traffic, bool stove, int cleanCount, int paidCount,
                int readyCount, int volume);
    void notify(bool positive);
    void pause(bool paused);

private:
    struct Output;
    std::unique_ptr<Output> output_;
};
}
