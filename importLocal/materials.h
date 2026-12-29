#include <defs.h>
#include <shaderclass.h>

#include <iostream>
#include <vector>
using namespace std;

#pragma once

struct Material
{
     float shininess;
     float specularStrength;
     glm::vec4 specularColor; 
     glm::vec3 objectColor;
};

enum MaterialID{
     MAT_WAXY,
     MAT_PLAIN
};

Material waxyThing = {2.0f, 0.3f, glm::vec4(1.0, 1.0, 0.0, 0.5), glm::vec3(0.3f, 0.3f, 0.3f)};
Material basic = {2.0f, 0.3f, glm::vec4(1.0, 1.0, 0.0, 0.5), glm::vec3(0.3f, 0.3f, 0.3f)};

std::vector<Material> materials = {waxyThing, basic};

void setupMaterials(){
     lightingShader->use();
     for (size_t i = 0; i < materials.size(); i++){
          const Material &m = materials[i];
          std::string name = "materials[" + std::to_string(i) + "].";

          lightingShader->setFloat(name + "specularStrength", m.specularStrength);
          lightingShader->setVec4(name + "specularColor", m.specularColor);
          lightingShader->setFloat(name + "shininess", m.shininess);
          lightingShader->setVec3(name + "objectColor", m.objectColor);
     }
}