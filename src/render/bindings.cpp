#include <string>

#include "core/glad.hpp"
#include "core/logger.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "systems/render_system.hpp"

GLint RenderSystem::get_uniform_loc(GLuint program, const std::string& name, bool strict) {
    const std::string key = std::to_string(program) + "/" + name;
    const GLint uniform_loc =
        loc_cache.count(key) ? loc_cache.at(key) : loc_cache[key] = glGetUniformLocation(program, name.c_str());
    if (strict && uniform_loc < 0) {
        logger.fatal("Cannot bind uniform named '%s' to shader", name);
        assert(false);
    }
    return uniform_loc;
}

GLint RenderSystem::get_attrib_loc(GLuint program, const std::string& name, bool strict) {
    const std::string key = std::to_string(program) + "/" + name;
    const GLint attrib_loc =
        loc_cache.count(key) ? loc_cache.at(key) : loc_cache[key] = glGetAttribLocation(program, name.c_str());
    if (strict && attrib_loc < 0) {
        logger.fatal("Cannot bind uniform named '%s' to shader", name);
        assert(false);
    }
    return attrib_loc;
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::mat3& mat, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniformMatrix3fv(uniform_loc, 1, GL_FALSE, glm::value_ptr(mat));
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::mat4& mat, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniformMatrix4fv(uniform_loc, 1, GL_FALSE, glm::value_ptr(mat));
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::mat4x3& mat, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniformMatrix4x3fv(uniform_loc, 1, GL_FALSE, glm::value_ptr(mat));
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, float f, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform1f(uniform_loc, f);
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::vec2& vec, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform2fv(uniform_loc, 1, glm::value_ptr(vec));
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::vec3& vec, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform3fv(uniform_loc, 1, glm::value_ptr(vec));
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::vec4& vec, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform4fv(uniform_loc, 1, glm::value_ptr(vec));
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, int i, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform1i(uniform_loc, i);
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::ivec2& ivec, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform2iv(uniform_loc, 1, glm::value_ptr(ivec));
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::ivec3& ivec, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform3iv(uniform_loc, 1, glm::value_ptr(ivec));
    gl_has_errors();
}

void RenderSystem::bind_uniform(GLuint program, const std::string& name, const glm::ivec4& ivec, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform4iv(uniform_loc, 1, glm::value_ptr(ivec));
    gl_has_errors();
}

void RenderSystem::bind_texture(GLuint program, const std::string& name, GLuint tid, int loc, bool strict) {
    const auto uniform_loc = get_uniform_loc(program, name, strict);
    glUniform1i(uniform_loc, loc);
    glActiveTexture(GL_TEXTURE0 + loc);
    glBindTexture(GL_TEXTURE_2D, tid);
    gl_has_errors();
}

void RenderSystem::bind_vertices(GLuint program, const std::string& name, int size, int type, int normalized,
                                 int stride, size_t offset, bool is_instanced, bool strict) {
    const GLint int_attrib_loc = get_attrib_loc(program, name);
    if (strict && int_attrib_loc < 0) {
        logger.fatal("Cannot bind attribute named '%s' to shader", name);
        assert(false);
    }

    const auto uint_attrib_loc = static_cast<GLuint>(int_attrib_loc);

    glEnableVertexAttribArray(uint_attrib_loc);

    // Use glVertexAttribIPointer for integer types
    if (type == GL_INT || type == GL_UNSIGNED_INT || type == GL_SHORT || type == GL_UNSIGNED_SHORT || type == GL_BYTE ||
        type == GL_UNSIGNED_BYTE) {
        glVertexAttribIPointer(uint_attrib_loc, size, type, stride, reinterpret_cast<void*>(offset));
    } else {
        glVertexAttribPointer(uint_attrib_loc, size, type, normalized, stride, reinterpret_cast<void*>(offset));
    }

    if (is_instanced) {
        glVertexAttribDivisor(uint_attrib_loc, 1);
    }
    gl_has_errors();
}

void RenderSystem::bind_instance_mat3(GLuint program, const std::string& name, int stride, size_t offset, bool strict) {
    const GLint int_attrib_loc = get_attrib_loc(program, name);
    if (strict && int_attrib_loc < 0) {
        logger.fatal("Cannot bind attribute named '%s' to shader", name);
        assert(false);
    }

    const auto uint_attrib_loc = static_cast<GLuint>(int_attrib_loc);

    for (int i = 0; i < 3; i++) {
        glEnableVertexAttribArray(uint_attrib_loc + i);
        glVertexAttribPointer(uint_attrib_loc + i, 3, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<void*>(offset + i * sizeof(glm::vec3)));
        glVertexAttribDivisor(uint_attrib_loc + i, 1);
    }
    gl_has_errors();
}

void RenderSystem::bind_instance_mat4(GLuint program, const std::string& name, int stride, size_t offset, bool strict) {
    const GLint int_attrib_loc = get_attrib_loc(program, name);
    if (strict && int_attrib_loc < 0) {
        logger.fatal("Cannot bind attribute named '%s' to shader", name);
        assert(false);
    }

    const auto uint_attrib_loc = static_cast<GLuint>(int_attrib_loc);

    for (int i = 0; i < 4; i++) {
        glEnableVertexAttribArray(uint_attrib_loc + i);
        glVertexAttribPointer(uint_attrib_loc + i, 4, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<void*>(offset + i * sizeof(vec4)));
        glVertexAttribDivisor(uint_attrib_loc + i, 1);
    }
    gl_has_errors();
}
