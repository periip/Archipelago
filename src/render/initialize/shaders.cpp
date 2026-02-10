#include <sstream>

#include "core/common.hpp"
#include "systems/render_system.hpp"
#include <sstream>

// Compiles vertex/fragment shaders
inline void RenderSystem::gl_compile_shader(const std::string& key, GLuint type,
                                            GLuint shader) {
    glCompileShader(shader);
    gl_has_errors();
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_FALSE) {
        GLint log_len;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_len);
        std::vector<char> log(log_len);
        glGetShaderInfoLog(shader, log_len, &log_len, log.data());
        glDeleteShader(shader);

        gl_has_errors();
        logger.fatal(format("Cannot compile %s.%s.glsl\nLog data:\n%s",
                            key.c_str(), type == GL_VERTEX_SHADER ? "vs" : "fs",
                            log.data()));
        assert(false);
    }
}

inline void RenderSystem::gl_load_shader(const std::string& key,
                                         const std::string& vs,
                                         const std::string& fs) {
    auto vs_c_str = vs.c_str();
    auto fs_c_str = fs.c_str();
    auto vs_len = static_cast<int>(vs.size());
    auto fs_len = static_cast<int>(fs.size());
    GLuint const vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vs_c_str, &vs_len);
    GLuint const fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fs_c_str, &fs_len);
    gl_has_errors();

    // Compile shaders before attaching/linking
    gl_compile_shader(key, GL_VERTEX_SHADER, vertex);
    gl_compile_shader(key, GL_FRAGMENT_SHADER, fragment);
    logger.info(format("Compiled shaders %s", key.c_str()));

    // Linking to a shader program
    GLuint const out_program = glCreateProgram();
    glAttachShader(out_program, vertex);
    glAttachShader(out_program, fragment);
    glLinkProgram(out_program);
    gl_has_errors();

    GLint is_linked = GL_FALSE;
    glGetProgramiv(out_program, GL_LINK_STATUS, &is_linked);
    if (is_linked == GL_FALSE) {
        GLint log_len;
        glGetProgramiv(out_program, GL_INFO_LOG_LENGTH, &log_len);
        std::vector<char> log(log_len);
        glGetProgramInfoLog(out_program, log_len, &log_len, log.data());
        gl_has_errors();

        logger.fatal(
            format("Cannot bind %s.vs.glsl and %s.fs.glsl\nLog data:\n%s)",
                   key.c_str(), key.c_str(), log.data()));
        assert(false);
    }

    glDetachShader(out_program, vertex);
    glDetachShader(out_program, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    gl_has_errors();

    // Index the shader with the key
    shaders[key] = out_program;
}

void RenderSystem::gl_load_all_shaders() {
    auto shader_root_path = shader_path("");
    std::filesystem::path const shader_directory = shader_root_path;
    logger.info(format("Loading shaders from %s", shader_root_path.c_str()));
    std::unordered_map<std::string, std::string> vs_programs;
    std::unordered_map<std::string, std::string> fs_programs;

    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(shader_directory)) {
        if (std::filesystem::is_regular_file(entry)) {
            // Prevent loading any non-glsl files
            if (entry.path().extension() != ".glsl") {
                logger.warn(format(
                    "Non shader file %s appears in shader directory, skipping",
                    entry.path().c_str()));
                continue;
            }

            auto shader_key = trim_path_prefix(entry.path(), shader_directory);
            // Magic: remove 8 last characters (pairs them by name)
            shader_key.erase(shader_key.end() - 8, shader_key.end());
            auto shader_type = entry.path().stem().extension();

            GLuint gl_shader_type;
            // Prevent loading any non vertex / fragment shaders
            if (!(shader_type == ".vs" || shader_type == ".fs")) {
                logger.warn(format("Unknown shader type for file %s, skipping",
                                   entry.path().c_str()));
                continue;
            }

            // load to appropriate directory
            std::ifstream fs(entry.path());
            std::stringstream ss;
            ss << fs.rdbuf();

            if (shader_type == ".vs") {
                vs_programs[shader_key] = ss.str();
            } else {
                fs_programs[shader_key] = ss.str();
            }

            fs.close();
        }
    }

    for (const auto& [key, program] : vs_programs) {
        if (fs_programs.find(key) == fs_programs.end()) {
            logger.warn(
                format("%s.vs.glsl cannot find corresponding fragment shader, "
                       "skipping",
                       key.c_str()));
            continue;
        }
        // Linkable
        gl_load_shader(key, program, fs_programs[key]);
        logger.debug(
            format("Successfully loaded shaders %s.vs.glsl, %s.fs.glsl",
                   key.c_str(), key.c_str()));
        fs_programs.erase(key);
    }

    for (const auto& [key, _] : fs_programs) {
        logger.warn(
            format("%s.fs.glsl cannot find corresponding vertex shader, "
                   "skipping",
                   key.c_str()));
    }

    logger.info(format("Loaded %d shader(s) from %s", shaders.size(),
                       shader_root_path.c_str()));
}
