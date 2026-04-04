#pragma once

#include <algorithm>
#include <functional>
#include <vector>

#include "core/ecs/components.hpp"

/**
 * @brief A basic event dispatcher. Events are registered using `register`
 * and are then invoked when the event dispatchers `dispatch` is invoked.
 * @tparam Args The types of args provided by this event.
 */
template <class... Args>
class Event {
    int next_id = 0;
    std::vector<std::pair<int, std::function<void(Args...)>>> listeners;

public:
    /**
     * Adds a new listener to this event.
     * @param listener The function to invoke when this event dispatches.
     * @return The id of the listener (for use in remove)
     */
    int listen(std::function<void(Args...)> listener) {
        listeners.emplace_back(next_id, std::move(listener));
        return next_id++;
    }

    /**
     * Add a method as a listener to this event.
     * @tparam T The Class the method belongs to.
     * @param obj The instance of the class to invoke upon.
     * @param method The method to invoke when this event dispatches.
     * @return The id of the listener (for use in remove)
     */
    template <class T>
    int listen(T* obj, void (T::*method)(Args...)) {
        return listen([obj, method](Args... args) { (obj->*method)(std::forward<Args>(args)...); });
    }

    /**
     * Removes a listener from this event.
     * @param id The id of the listener. Has no action if this does not exist.
     */
    void remove(const int id) {
        listeners.erase(std::remove_if(listeners.begin(), listeners.end(), [id](auto& p) { return p.first == id; }),
                        listeners.end());
    }

    /**
     * Dispatches to all listeners of this event.
     * @tparam CallArgs The types of the arguments the dispatcher was invoked
     * with. Used to forward l-value/r-value states to listeners.
     * @param args The arguments the dispatcher was invoked with.
     */
    template <class... CallArgs>
    void dispatch(CallArgs&&... args) const {
        // Note: This is not currently re-entrant safe but copying listeners is
        // expensive.
        for (const auto& [id, listener] : listeners) {
            listener(std::forward<CallArgs>(args)...);
        }
    }
};

/**
 * A list of globally available events.
 */
inline Event<double, double> on_scroll;
inline Event<double, double> on_mouse_move;
inline Event<int, int, int> on_mouse_button;
inline Event<int, int, int, int> on_key_pressed;
inline Event<int, int> on_resize;
inline Event<void*> on_any_window_opened;
inline Event<const ItemType&> on_consume_item;
