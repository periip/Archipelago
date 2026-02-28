// stlib
#include "systems/physics/load_mesh.hpp"

#include <iostream>
#include <sstream>

// Very, VERY simple OBJ loader from https://github.com/opengl-tutorials/ogl tutorial 7
// (modified to also read vertex color and omit uv and normals)
// further modified from A1 template - blake
// i don't feel like fixing this to make it comply with clang-tidy since it's predominantly code we borrowed from
// elsewhere so i am turning off clang for this file specifically

// NOLINTBEGIN
bool loadFromObjFile(std::string obj_path, TriangleMesh& tm) {
    // disable warnings about fscanf and fopen on Windows
#ifdef _MSC_VER
#pragma warning(disable : 4996)
#endif

    printf("Loading OBJ file %s...\n", obj_path.c_str());

    FILE* file = fopen(obj_path.c_str(), "r");
    if (file == NULL) {
        printf("Impossible to open the file ! Are you in the right path ? See Tutorial 1 for details\n");
        return false;
    }

    std::vector<MeshPoint> points = {};
    std::vector<uint16_t> indices = {};

    while (1) {
        char lineHeader[256];
        // read the first word of the line
        int res = fscanf(file, "%s", lineHeader);
        if (res == EOF) {
            break;  // EOF = End Of File. Quit the loop.
        }
        printf("Read line \n");

        if (strcmp(lineHeader, "v") == 0) {
            MeshPoint mp = {};
            float unused_pos;
            vec3 unused_vector;
            int matches = fscanf(file, "%f %f %f %f %f %f\n", &mp.local_pos.x, &unused_pos, &mp.local_pos.y,
                                 &unused_vector.x, &unused_vector.y, &unused_vector.z);
            points.push_back(mp);
        } else if (strcmp(lineHeader, "f") == 0) {
            unsigned int vertexIndex[3], normalIndex[3], uvIndex[3];

            int matches = fscanf(file, "%d %d %d\n", &vertexIndex[0], &vertexIndex[1], &vertexIndex[2]);
            if (matches == 1)  // try again
            {
                // Note first vertex index is already consumed by the first fscanf call (match ==1) since it aborts on
                // the first error
                matches = fscanf(file, "//%d %d//%d %d//%d\n", &normalIndex[0], &vertexIndex[1], &normalIndex[1],
                                 &vertexIndex[2], &normalIndex[2]);
                if (matches != 5)  // try again
                {
                    matches = fscanf(file, "%d/%d %d/%d/%d %d/%d/%d\n", &uvIndex[0], &normalIndex[0], &vertexIndex[1],
                                     &uvIndex[1], &normalIndex[1], &vertexIndex[2], &uvIndex[2], &normalIndex[2]);
                    if (matches != 8) {
                        printf("File can't be read by our simple parser :-( Try exporting with other options\n");
                        fclose(file);
                        return false;
                    }
                }
            }

            // -1 since .obj starts counting at 1 and OpenGL starts at 0
            indices.push_back((uint16_t)vertexIndex[0] - 1);
            indices.push_back((uint16_t)vertexIndex[1] - 1);
            indices.push_back((uint16_t)vertexIndex[2] - 1);

        } else {
            // Probably a comment, eat up the rest of the line
            char stupidBuffer[1000];
            fgets(stupidBuffer, 1000, file);
        }
    }
    fclose(file);

    for (int i = 0; i < indices.size(); i += 3) {
        const Triangle t = {{points.at(indices.at(i)), points.at(indices.at(i + 1)), points.at(indices.at(i + 2))}};
        tm.trigs.push_back(t);
    }

    return true;
}

// NOLINTEND
