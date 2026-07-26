#include <glm/glm.hpp>
#include <vector>
#include <cmath>

std::vector<glm::vec3> sphereVertices;
std::vector<glm::vec2> sphereUVs;
std::vector<unsigned int> sphereIndices;

void GenerateSphere(float radius, int latitudes, int longitudes)
{
     constexpr float PI = 3.14159265358979323846f;

     if (longitudes < 3)
          longitudes = 3;
     if (latitudes < 2)
          latitudes = 2;

     float deltaLat = PI / latitudes;
     float deltaLong = 2 * PI / longitudes;

     for (int i = 0; i <= latitudes; ++i)
     {
          float latAngle = PI / 2 - i * deltaLat;
          float xy = radius * cosf(latAngle);
          float z = radius * sinf(latAngle);

          for (int j = 0; j <= longitudes; ++j)
          {
               float longAngle = j * deltaLong;
               glm::vec3 pos(xy * cosf(longAngle), xy * sinf(longAngle), z);
               glm::vec2 uv((float)j / longitudes, (float)i / latitudes);

               sphereVertices.push_back(pos);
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

//cube
float cubeVertices[] = {
     -0.5f, -0.5f, -0.5f,
     0.5f, -0.5f, -0.5f,
     0.5f, 0.5f, -0.5f,
     -0.5f, 0.5f, -0.5f,
     -0.5f, -0.5f, 0.5f,
     0.5f, -0.5f, 0.5f,
     0.5f, 0.5f, 0.5f,
     -0.5f, 0.5f, 0.5f,
   };

unsigned int cubeIndices[] = {
     0, 1, 2,
     2, 3, 0,

     4, 5, 6,
     6, 7, 4,

     7, 3, 0,
     0, 4, 7, 

     6, 2, 1, 
     1, 5, 6,

     0, 1, 5,
     5, 4, 0,

     3, 2, 6, 
     6, 7, 3
};