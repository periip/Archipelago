#pragma once

#include "core/ecs/components.hpp"

class AnimationStateHandler {
    static Logger logger;

    static void pop_animate_item(Animate& animate);

public:
    /**
     * @brief Adds a new AnimateItem to the animate stack.
     * @param animate The `Animate` component
     * @param texture The texture to be rendered
     * @param loop Whether the animation should loop
     * @param interval The time in milliseconds between frame changes
     * @param channel The channel for the texture
     * @param frame The frame for the texture. If set to -1, it will continue from the current frame of the animation,
     * else it starts from the specified frame with timer reset.
     * @param pop_when_complete Whether to pop the item when complete
     * @param propagate_frame Whether to propagate the frame to the next item when popping.
     */
    static void add_animate_item(Animate& animate, Sprite& sprite, Texture texture, bool loop, float interval,
                                 int channel, int frame = -1, bool pop_when_complete = false,
                                 bool propagate_frame = false);

    /**
     * @brief Adds a new AnimateItem to the animate stack.
     * @param animate The `Animate` component
     * @param texture_name The name of the texture to be rendered
     * @param loop Whether the animation should loop
     * @param interval The time in milliseconds between frame changes
     * @param channel The channel for the texture
     * @param frame The frame for the texture. If set to -1, it will continue from the current frame of the animation,
     * else it starts from the specified frame with timer reset.
     * @param pop_when_complete Whether to pop the item when complete
     * @param propagate_frame Whether to propagate the frame to the next item when popping.
     */
    static void add_animate_item(Animate& animate, Sprite& sprite, const std::string& texture_name, bool loop,
                                 float interval, int channel, int frame = -1, bool pop_when_complete = false,
                                 bool propagate_frame = false);

    /**
     * @brief Adds a new AnimateItem to the animate stack using Sprite. Useful for initializing the base state.
     * @param animate The `Animate` component
     * @param sprite The sprite to be rendered. The texture, channel and frame information will be extracted from the
     * sprite.
     * @param loop Whether the animation should loop
     * @param interval The time in milliseconds between frame changes
     * @param pop_when_complete Whether to pop the item when complete
     * @param propagate_frame Whether to propagate the frame to the next item when popping.
     */
    static void add_animate_item(Animate& animate, Sprite& sprite, bool loop, float interval,
                                 bool pop_when_complete = false, bool propagate_frame = false);

    static void pop_animate_item(Animate& animate, Sprite& sprite);
};
