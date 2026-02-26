#include "physics_system.hpp"

#include <sstream>

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"

constexpr float EPSILON = 1e-6;

void PhysicsSystem::init_coll_meshes() {
    Config config(config_path("physics.json"));
    auto json_array = config.get_optional<std::vector<std::string>>("meshNames");

    if (json_array.has_value()) {
        const std::vector<std::string>& mesh_names = json_array.value();

        for (const std::string& name : mesh_names) {
            std::ifstream v_file(mesh_path(name + ".vertices.txt"));

            if (!v_file.is_open()) {
                logger.info("Could not find a vertices file for mesh of name " + name);
                continue;
            }

            std::vector<MeshPoint> points = {};

            bool read_success = true;
            std::string current_line = "";
            while (getline(v_file, current_line)) {
                std::stringstream ss(current_line);
                std::string cont;
                const char delim = ' ';

                getline(ss, cont, delim);
                if (cont != "v") {
                    // line is not a vertex
                    read_success = false;
                    break;
                }

                std::vector<std::string> float_strs = {};

                while (getline(ss, cont, delim)) {
                    float_strs.push_back(cont);
                }

                if (float_strs.size() < 3) {
                    // line didn't have enough numbers
                    read_success = false;
                    break;
                }

                const MeshPoint mp = MeshPoint{vec2(std::stof(float_strs.at(0)), -1.f * std::stof(float_strs.at(2)))};
                points.push_back(mp);
            }

            v_file.close();

            if (read_success) {
                std::ifstream f_file(mesh_path(name + ".faces.txt"));

                if (!f_file.is_open()) {
                    logger.info("Could not find a faces file for mesh of name " + name);
                    continue;
                }

                std::vector<Triangle> trigs = {};

                current_line = "";

                while (getline(f_file, current_line)) {
                    std::stringstream ss(current_line);
                    std::string cont;
                    const char delim = ' ';

                    getline(ss, cont, delim);
                    if (cont != "f") {
                        // line is not a vertex
                        continue;
                    }

                    std::vector<int> indices = {};

                    while (getline(ss, cont, delim)) {
                        std::stringstream ss_inner(cont);
                        std::string index_str;
                        const char del = '/';

                        if (getline(ss_inner, index_str, del)) {
                            indices.push_back(std::stoi(index_str));
                        }
                    }

                    if (indices.size() < 3) {
                        // line didn't have enough numbers
                        continue;
                    }

                    const Triangle trig = {
                        {points.at(indices.at(0) - 1), points.at(indices.at(1) - 1), points.at(indices.at(2) - 1)}};

                    trigs.push_back(trig);
                }

                collision_meshes[name] = {trigs};

            } else {
                logger.info("Failed to read for mesh " + name);
            }
        }
    }
}

TriangleMesh PhysicsSystem::get_new_coll_mesh(const std::string& mesh_name) {
    return collision_meshes[mesh_name];
}

AABB PhysicsSystem::generate_aabb_from_mesh(const TriangleMesh& tm, const vec2 scale) {
    float largest_y = -FLT_MAX;
    float largest_x = -FLT_MAX;

    for (const Triangle& t : tm.trigs) {
        for (const MeshPoint& mp : t.points) {
            if (mp.local_pos.y > largest_y) {
                largest_y = mp.local_pos.y;
            }
            if (mp.local_pos.x > largest_x) {
                largest_x = mp.local_pos.x;
            }
        }
    }

    const vec2 upper_right = vec2(largest_x * scale.x, largest_y * scale.y);

    return {upper_right * vec2(-1.f, 1.f), upper_right, upper_right * vec2(-1.f, -1.f), upper_right * vec2(1.f, -1.f)};
}

void PhysicsSystem::initialize(const int a_priority) {
    init_coll_meshes();
    logger.info("Created %u meshes", collision_meshes.size());
    GameSystem::initialize(a_priority);
}

void PhysicsSystem::relocate_mesh_point(MeshPoint& mp, vec2 scale, vec2 origin) {
    mp.world_pos = origin + vec2(mp.local_pos.x * scale.x, mp.local_pos.y * scale.y);
}

void PhysicsSystem::update_mesh(TriangleMesh& tm, const Transform& t) {
    for (Triangle& trig : tm.trigs) {
        for (MeshPoint& mp : trig.points) {
            relocate_mesh_point(mp, t.scale, t.position);
        }
    }
}

void PhysicsSystem::step(const float dt) {
    const float step_seconds = dt / 1000.f;

    // Clear collisions from the last step
    registry.collisions.clear();

    registry.motions.for_each([&](const Entity& entity, Motion& motion) {
        // TODO(peyton): Decouple position and velocity
        if (glm::length2(motion.velocity) <= EPSILON) {
            return;
        }

        // Assume can only collide with textured entities since we need their
        // size, if we add invisible barriers later this may change (or we can
        // just use invisible textures)
        if (!registry.sprites.has(entity)) {
            return;
        }

        if (!registry.transforms.has(entity)) {
            logger.error("Entity %d has motion but no transform, skipping physics for this entity", entity.id());
            return;
        }

        auto& transform = registry.transforms.get(entity);

        // TODO(Alex): if anchoring is used in normal objects, we might need to add it to ensure the location of the
        // hitbox is correct
        const vec2& hitbox_size = registry.sprites.get(entity).texture.get_size();
        const bool has_aabb = registry.aabbs.has(entity);

        const float dx = motion.velocity.x * step_seconds;
        transform.position.x += dx;
        if (!Map::get_instance()->is_walkable(hitbox_size, transform.position)) {
            transform.position.x -= dx;
        }
        if (has_aabb && check_collisions(entity, transform)) {
            transform.position.x -= dx;
        }

        const float dy = motion.velocity.y * step_seconds;
        transform.position.y += dy;
        if (!Map::get_instance()->is_walkable(hitbox_size, transform.position)) {
            transform.position.y -= dy;
        }
        if (has_aabb && check_collisions(entity, transform)) {
            transform.position.y -= dy;
        }
    });
}

std::string PhysicsSystem::get_system_name() {
    return "PhysicsSystem";
}
