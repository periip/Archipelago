#pragma once

#include <algorithm>
#include <functional>
#include <vector>

template <class... Args>
class Event {
    int next_id = 0;
    std::vector<std::pair<int, std::function<void(Args...)>>> listeners;

public:
    int listen(std::function<void(Args...)> listener) {
        listeners.emplace_back(next_id, std::move(listener));
        return next_id++;
    }

    void remove(const int id) {
        listeners.erase(std::remove_if(listeners.begin(), listeners.end(),
                                       [id](auto& p) { return p.first == id; }),
                        listeners.end());
    }

    template <class... CallArgs>
    void dispatch(CallArgs&&... args) const {
        for (const auto& [id, listener] : listeners) {
            listener(std::forward<CallArgs>(args)...);
        }
    }
};
