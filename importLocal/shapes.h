#define _USE_MATH_DEFINES
#include <cmath>
#include <glm/glm.hpp>
#include <vector>

std::vector<glm::vec3> sphereVertices;
std::vector<glm::vec3> sphereNormals;
std::vector<glm::vec2> sphereUVs;
std::vector<unsigned int> sphereIndices;

void GenerateSphere(float radius, int latitudes, int longitudes)
{

     if (longitudes < 3)
          longitudes = 3;
     if (latitudes < 2)
          latitudes = 2;

     float deltaLat = M_PI / latitudes; //TODO wdym undefined
     float deltaLong = 2 * M_PI / longitudes;

     for (int i = 0; i <= latitudes; ++i)
     {
          float latAngle = M_PI / 2 - i * deltaLat;
          float xy = radius * cosf(latAngle);
          float z = radius * sinf(latAngle);

          for (int j = 0; j <= longitudes; ++j)
          {
               float longAngle = j * deltaLong;
               glm::vec3 pos(xy * cosf(longAngle), xy * sinf(longAngle), z);
               glm::vec2 uv((float)j / longitudes, (float)i / latitudes);

               sphereVertices.push_back(pos);
               sphereNormals.push_back(normalize(pos));
               sphereUVs.push_back(uv);
          }
     }

     unsigned int k1 = 0, k2 = longitudes + 1;
     for (int i = 0; i < latitudes; ++i)
     {
          k1 = i * (longitudes + 1);
          k2 = k1 + longitudes + 1;
          for (int j = 0; j < longitudes; ++j, ++k1, ++k2)
          {
               if (i != 0)
               {
                    sphereIndices.push_back(k1);
                    sphereIndices.push_back(k2);
                    sphereIndices.push_back(k1 + 1);
               }
               if (i != latitudes - 1)
               {
                    sphereIndices.push_back(k1 + 1);
                    sphereIndices.push_back(k2);
                    sphereIndices.push_back(k2 + 1);
               }
          }
     }
};

//normal = normalize(position) — the cube is centered on its own origin, so each
//corner's direction from center doubles as a smoothed vertex normal (same trick
//the sphere uses). Gives rounded-looking shading at edges/corners rather than
//sharp per-face normals, but keeps the vertex count/indexing simple.
float cubeVertices[] = {
     -0.5f, -0.5f, -0.5f, -0.577350f, -0.577350f, -0.577350f,
     0.5f, -0.5f, -0.5f, 0.577350f, -0.577350f, -0.577350f,
     0.5f, 0.5f, -0.5f, 0.577350f, 0.577350f, -0.577350f,
     -0.5f, 0.5f, -0.5f, -0.577350f, 0.577350f, -0.577350f,
     -0.5f, -0.5f, 0.5f, -0.577350f, -0.577350f, 0.577350f,
     0.5f, -0.5f, 0.5f, 0.577350f, -0.577350f, 0.577350f,
     0.5f, 0.5f, 0.5f, 0.577350f, 0.577350f, 0.577350f,
     -0.5f, 0.5f, 0.5f, -0.577350f, 0.577350f, 0.577350f,
   };

unsigned int cubeIndices[] = {
     0, 2, 1,
     2, 0, 3,

     4, 5, 6,
     6, 7, 4,

     7, 3, 0,
     0, 4, 7,

     6, 1, 2,
     1, 6, 5,

     0, 1, 5,
     5, 4, 0,

     3, 6, 2,
     6, 3, 7
};