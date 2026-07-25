// glActiveTexture(GL_TEXTURE0);
// glBindTexture(GL_TEXTURE_2D, screenTexture);

// if (isEyeAdaptationEnabled)
// {
//      glGenerateMipmap(GL_TEXTURE_2D); // Generate mipmaps every frame
//      glm::vec3 luminescence;
//      glGetTexImage(GL_TEXTURE_2D, 10, GL_RGB, GL_FLOAT, &luminescence);                                // Read the value from the lowest mip level
//      const float lum = 0.2126f * luminescence.r + 0.7152f * luminescence.g + 0.0722f * luminescence.b; // Calculate a weighted average

//      const float adjSpeed = 0.05f;
//      sceneExposure = glm::lerp(sceneExposure, 0.5f / lum * sceneExposureMultiplier, adjSpeed); // Gradually adjust the exposure
//      sceneExposure = glm::clamp(sceneExposure, sceneExposureRangeMin, sceneExposureRangeMax);  // Don't let it go over or under a specified min/max range

//      pScreenShader->SetFloat("uExposure", sceneExposure);
// }