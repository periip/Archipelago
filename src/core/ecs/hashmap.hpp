#pragma once

template <class T>
class ECSHashMap {
    const static unsigned char BUCKET_SIZE = 4;
    unsigned int alloc_size;
    std::vector<std::array<std::pair<unsigned int, T>, BUCKET_SIZE>> id_to_components;

    unsigned int hash_func(unsigned int id) {
        return id & (alloc_size - 1);
    }

    void rehash() {
        alloc_size <<= 1;
        id_to_components.resize(alloc_size);
        std::vector<char> cnter(alloc_size >> 1);
        for (unsigned int i = 0; i < (alloc_size >> 1); i++) {
            int ptr = 0;
            for (unsigned char j = 0; j < BUCKET_SIZE; j++) {
                if (id_to_components[i][j].first == 0) {
                    continue;
                }

                auto entity_id = id_to_components[i][j].first;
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

public:
    explicit ECSHashMap(unsigned int a_alloc_size = 2) : alloc_size(a_alloc_size), id_to_components(alloc_size) {
        assert(alloc_size != 0 && ((alloc_size & (alloc_size - 1)) == 0) && "Allocation size must be power of 2");
    }

    T& at(unsigned int id) {
        auto hash_val = hash_func(id);
        for (auto i = 0; i < BUCKET_SIZE; i++) {
            if (id_to_components[hash_val][i].first == id) {
                return id_to_components[hash_val][i].second;
            }
        }

        assert(false && "Entity ID does not exist in the hasmap");
    }

    bool count(unsigned int id) {
        if (id == 0) {
            return false;
        }

        const auto hash_val = hash_func(id);
        unsigned char i;
        for (i = 0; i < BUCKET_SIZE; i += 4) {
            if (id_to_components[hash_val][i].first == id || id_to_components[hash_val][i + 1].first == id ||
                id_to_components[hash_val][i + 2].first == id || id_to_components[hash_val][i + 3].first == id) {
                return true;
            }
        }

        for (; i < BUCKET_SIZE; i++) {
            if (id_to_components[hash_val][i].first == id) {
                return true;
            }
        }
        return false;
    }

    void erase(unsigned int id) {
        const auto hash_val = hash_func(id);
        for (unsigned char i = 0; i < BUCKET_SIZE; i++) {
            if (id_to_components[hash_val][i].first == id) {
                for (unsigned char j = i + 1; j < BUCKET_SIZE; j++) {
                    id_to_components[hash_val][j - 1] = id_to_components[hash_val][j];
                }
                id_to_components[hash_val].back() = {};
            }
        }
    }

    void clear() {
        for (unsigned int i = 0; i < alloc_size; i++) {
            id_to_components[i].fill({});
        }
    }

    T& operator[](unsigned int id) {
        assert(id != 0 && "Entity ID equal to 0 not allowed");

        auto hash_val = hash_func(id);
        for (auto i = 0; i < BUCKET_SIZE; i++) {
            if (id_to_components[hash_val][i].first == id) {
                return id_to_components[hash_val][i].second;
            }
        }

        while (id_to_components[hash_val].back().first != 0) {
            rehash();
            hash_val = hash_func(id);
        }

        for (auto i = 0; i < BUCKET_SIZE; i++) {
            if (id_to_components[hash_val][i].first == 0) {
                id_to_components[hash_val][i].first = id;
                return id_to_components[hash_val][i].second;
            }
        }

        assert(false && "Cannot allocate space for new ID");
    }
};
