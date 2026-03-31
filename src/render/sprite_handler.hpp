#pragma once

#include "core/ecs/components.hpp"
#include "render/anchors.hpp"
#include "render/texture.hpp"

class SpriteHandler {
    static Logger logger;

public:
    /**
     * @brief Create a sprite object based on texture name
     *
     * @param texture_name
     * @param layer
     * @param anchor
     * @param channel
     * @param frame
     * @return Sprite
     */
    static Sprite create_sprite(const std::string& texture_name, LayerType layer, Anchor anchor = Anchors::CENTER,
                                int channel = 0, int frame = 0);
    /**
     * @brief Create a sprite object based on `Texture` object
     *
     * @param texture
     * @param layer
     * @param anchor
     * @param channel
     * @param frame
     * @return Sprite
     */
    static Sprite create_sprite(Texture& texture, LayerType layer, Anchor anchor = Anchors::CENTER, int channel = 0,
                                int frame = 0);
    /**
     * @brief Create a sprite object based on another `Sprite` object
     *
     * @param sprite
     * @param layer
     * @param anchor
     * @return Sprite
     */
    static Sprite create_sprite(const Sprite& sprite, LayerType layer, Anchor anchor = Anchors::CENTER);
    /**
     * @brief Set the texture of sprite object with a texture name
     *
     * @param sprite
     * @param texture_name
     * @param channel If the value equals to -1, then channel will be inheritted
     * @param start_frame If the value equals to -1, then the frame will be inheritted
     */
    static void set_texture_of_sprite(Sprite& sprite, const std::string& texture_name, int channel = -1,
                                      int start_frame = -1);
    /**
     * @brief Set the texture of sprite object
     *
     * @param sprite
     * @param texture
     * @param channel If the value equals to -1, then channel will be inheritted
     * @param start_frame If the value equals to -1, then the frame will be inheritted
     */
    static void set_texture_of_sprite(Sprite& sprite, const Texture& texture, int channel = -1, int start_frame = -1);
    /**
     * @brief Set the channel of the animation of the sprite object
     *
     * @param sprite
     * @param channel If the value equals to -1, then channel will be inheritted
     * @param start_frame If the value equals to -1, then the frame will be inheritted
     * @param strict If true, `channel` and `start_frame` must be less than maximum channel and maximum frame
     * @return true The channel number (and possibly `start_frame`) has been set successfully
     * @return false The channel number (or possibly `start_frame`) cannot be set due to out of range
     */
    static bool set_channel_of_sprite(Sprite& sprite, int channel, int start_frame = -1, bool strict = false);
    /**
     * @brief Set the frame of the animation of the sprite object
     *
     * @param sprite
     * @param frame If the value equals to -1, then the frame will be inheritted
     * @param strict If true, `frame` must be less than maximum frame
     * @return true The frame number has been set successfully
     * @return false The frame number cannot be set due to out of range
     */
    static bool set_frame_of_sprite(Sprite& sprite, int frame, bool strict = false);

    /**
     * @brief Shift the channel and frame of the sprite object by the given offset.
     *
     * @param sprite
     * @param channel_offset The offset to shift the channel by
     * @param frame_offset The offset to shift the frame by
     * @return true The channel and frame has been shifted successfully
     * @return false The channel or frame cannot be shifted due to out of range after shifting
     */
    static bool shift_img_loc_of_sprite(Sprite& sprite, int channel_offset, int frame_offset, bool strict = false);
};
