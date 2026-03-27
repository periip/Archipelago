// internal
#include "ecs.hpp"

// All we need to store besides the containers is the id of every entity and
// callbacks to be able to remove entities across containers
unsigned int Entity::id_count = 1;

ECSHashMap::ECSHashMap() : alloc_size(2), id_to_components(2) {}

unsigned int ECSHashMap::hash_func(unsigned int id) {
    return id & (alloc_size - 1);
}

void ECSHashMap::rehash() {
    alloc_size <<= 1;
    id_to_components.resize(alloc_size);
    std::vector<char> cnter(alloc_size >> 1);
    for (unsigned int i = 0; i < (alloc_size >> 1); i++) {
        int ptr = 0;
        for (unsigned char j = 0; j < BUCKET_SIZE; j++) {
            if (id_to_components[i][j].id == 0) {
                continue;
            }

            auto entity_id = id_to_components[i][j].id;
            auto new_hash_val = hash_func(entity_id);
            if (new_hash_val != i) {
                id_to_components[new_hash_val][cnter[i]++] = id_to_components[i][j];
                id_to_components[i][j] = {};
            } else if (j != ptr) {
                std::swap(id_to_components[i][ptr++], id_to_components[i][j]);
            } else {
                ptr++;
            }
        }
    }
}

bool ECSHashMap::count(unsigned int id) {
    if (id == 0) {
        return false;
    }

    const auto hash_val = hash_func(id);
    unsigned char i;
    for (i = 0; i < BUCKET_SIZE; i += 4) {
        if (id_to_components[hash_val][i].id == id || id_to_components[hash_val][i + 1].id == id ||
            id_to_components[hash_val][i + 2].id == id || id_to_components[hash_val][i + 3].id == id) {
            return true;
        }
    }

    for (; i < BUCKET_SIZE; i++) {
        if (id_to_components[hash_val][i].id == id) {
            return true;
        }
    }
    return false;
}

void ECSHashMap::erase(unsigned int id) {
    const auto hash_val = hash_func(id);
    for (unsigned char i = 0; i < BUCKET_SIZE; i++) {
        if (id_to_components[hash_val][i].id == id) {
            for (unsigned char j = i + 1; j < BUCKET_SIZE; j++) {
                id_to_components[hash_val][j - 1] = id_to_components[hash_val][j];
            }
            id_to_components[hash_val].back() = {};
        }
    }
}

void ECSHashMap::clear() {
    for (unsigned int i = 0; i < alloc_size; i++) {
        id_to_components[i].fill({});
    }
}

unsigned int& ECSHashMap::operator[](unsigned int id) {
    assert(id != 0 && "Entity ID equal to 0 not allowed");

    auto hash_val = hash_func(id);
    for (auto i = 0; i < BUCKET_SIZE; i++) {
        if (id_to_components[hash_val][i].id == id) {
            return id_to_components[hash_val][i].component_id;
        }
    }

    while (id_to_components[hash_val].back().id != 0) {
        rehash();
        hash_val = hash_func(id);
    }

    for (auto i = 0; i < BUCKET_SIZE; i++) {
        if (id_to_components[hash_val][i].id == 0) {
            id_to_components[hash_val][i].id = id;
            return id_to_components[hash_val][i].component_id;
        }
    }

    assert(false && "Cannot allocate space for new ID");
}
