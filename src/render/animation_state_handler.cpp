#include "animation_state_handler.hpp"

#include <string>

#include "core/ecs/components.hpp"
#include "render/sprite_handler.hpp"
#include "systems/render_system.hpp"

Logger AnimationStateHandler::logger = Logger("AnimationStateHandler", LoggerCategory::Render);

void AnimationStateHandler::add_animate_item(Animate& animate, Sprite& sprite, Texture texture, bool loop,
                                             float interval, int channel, int frame, bool pop_when_complete,
                                             bool propagate_to_next_frame) {
    if (frame == -1) {
        frame = animate.item_stack.empty() ? 0 : animate.item_stack.back().frame;
    } else {
        // Start from scratch, reset the timer
        animate.timer = interval;
    }

    SpriteHandler::set_texture_of_sprite(sprite, texture, channel, frame);
    animate.item_stack.emplace_back(loop, pop_when_complete, propagate_to_next_frame, interval, std::move(texture),
                                    channel, frame);
}

void AnimationStateHandler::add_animate_item(Animate& animate, Sprite& sprite, const std::string& texture_name,
                                             bool loop, float interval, int channel, int frame, bool pop_when_complete,
                                             bool propagate_to_next_frame) {
    add_animate_item(animate, sprite, RenderSystem::get_instance()->query_texture(texture_name), loop, interval,
                     channel, frame, pop_when_complete, propagate_to_next_frame);
}

void AnimationStateHandler::add_animate_item(Animate& animate, Sprite& sprite, bool loop, float interval,
                                             bool pop_when_complete, bool propagate_to_next_frame) {
    add_animate_item(animate, sprite, sprite.texture, loop, interval, sprite.channel, sprite.frame, pop_when_complete,
                     propagate_to_next_frame);
}

void AnimationStateHandler::pop_animate_item(Animate& animate) {
    assert(animate.item_stack.size() > 1 &&
           "Popping the last item of the animation stack will leave it in an invalid state as there is no sprite to "
           "render");
    if (animate.item_stack.back().propagate_frame) {
        // Propagate the frame of the popped item to the new top item if needed
        auto top_item_frame = animate.item_stack.back().frame;
        animate.item_stack.pop_back();
        animate.item_stack.back().frame = top_item_frame;
    } else {
        animate.item_stack.pop_back();
        animate.timer = 0.f;  // Reset timer to apply the new top item's frame immediately
    }
}

void AnimationStateHandler::pop_animate_item(Animate& animate, Sprite& sprite) {
    pop_animate_item(animate);
    const auto& next_animate_item = animate.item_stack.back();
    SpriteHandler::set_texture_of_sprite(sprite, next_animate_item.texture, next_animate_item.channel,
                                         next_animate_item.frame);
}
